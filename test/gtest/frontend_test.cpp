#include <gtest/gtest.h>

#include <cstdio>
#include <memory>
#include <sstream>
#include <utility>

#include "frontends/common/constantFolding.h"
#include "frontends/common/parseInput.h"
#include "frontends/common/resolveReferences/referenceMap.h"
#include "frontends/common/resolveReferences/resolveReferences.h"
#include "frontends/p4/moveDeclarations.h"
#include "frontends/p4/parseAnnotations.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "frontends/parsers/parserDriver.h"
#include "helpers.h"
#include "ir/ir.h"
#include "ir/pass_manager.h"
#include "lib/compile_context.h"
#include "lib/log.h"

namespace P4::Test {

struct P4CFrontend : P4CTest {
    void addPasses(std::initializer_list<PassManager::VisitorRef> passes) { pm.addPasses(passes); }

    const IR::Node *parseAndProcess(std::string program) {
        const auto *pgm = P4::parseP4String(program);
        EXPECT_TRUE(pgm);
        EXPECT_EQ(::P4::errorCount(), 0);
        if (!pgm) {
            return nullptr;
        }
        return pgm->apply(pm);
    }

    PassManager pm;
};

TEST_F(P4CFrontend, UnknownAnnotationWithUnrelatedEnclosingNoWarn) {
    auto &options = GTestContext::get().options();
    options.langVersion = CompilerOptions::FrontendVersion::P4_16;
    options.doNotPreprocess = true;
    options.file = P4CTestEnvironment::getProjectRoot() / "testdata/core/issue6239.p4";
    const auto *program = parseP4File(options);
    ASSERT_NE(program, nullptr);

    RedirectStderr diagnostics;
    ASSERT_NE(program->apply(ParseAnnotations(/*warn=*/true)), nullptr);
    EXPECT_EQ(::P4::errorCount(), 0);
    EXPECT_EQ(::P4::warningCount(), 1);
    EXPECT_TRUE(diagnostics.contains("Unknown annotation: unknown_annotation"));
}

TEST_F(P4CFrontend, UnknownAnnotationsRespectEnclosingNoWarn) {
    addPasses({new ParseAnnotations(/*warn=*/true)});
    auto program = P4_SOURCE(R"(
        @foreign_local("value")
        @noWarn("unknown")
        extern Suppressed {
            Suppressed(@unknown_annotation("value") bit<8> value);
        }
        @noWarn("unknown")
        control SuppressedControl()(@foreign_control("value") bit<8> value) {
            apply {}
        }
        extern Reported {
            Reported(@unknown_annotation("value") bit<8> first,
                     @unknown_annotation("value") bit<8> second);
        }
    )");

    RedirectStderr diagnostics;
    ASSERT_NE(parseAndProcess(program), nullptr);
    EXPECT_EQ(::P4::warningCount(), 1);
    EXPECT_TRUE(diagnostics.contains("Reported(@unknown_annotation"));
}

struct P4CFrontendEnumValidation : P4CFrontend {
    P4CFrontendEnumValidation() {
        addPasses({new P4::DoConstantFolding(), new P4::TypeInference(&typeMap, false, false)});
    }

    P4::TypeMap typeMap;
};

TEST_F(P4CFrontend, ParseStdioAcrossBufferBoundaries) {
    std::unique_ptr<FILE, int (*)(FILE *)> input(std::tmpfile(), &std::fclose);
    ASSERT_NE(input, nullptr);
    // Start after a stdio read to exercise buffering on the caller's FILE*.
    const std::string source = "x/*" + std::string(16384, ' ') + "*/\nconst bit<8> value = 42;";
    ASSERT_EQ(std::fwrite(source.data(), 1, source.size(), input.get()), source.size());
    std::rewind(input.get());
    ASSERT_EQ(std::fgetc(input.get()), 'x');

    const auto *program = P4ParserDriver::parse(input.get(), "stdio.p4");
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(program->objects.size(), 1U);
    const auto *constant = program->objects.at(0)->to<IR::Declaration_Constant>();
    ASSERT_NE(constant, nullptr);
    EXPECT_EQ(constant->name, "value");
    EXPECT_EQ(constant->initializer->checkedTo<IR::Constant>()->value, 42);
    EXPECT_EQ(errorCount(), 0U);

    // Parsing must not close the caller's FILE*.
    std::rewind(input.get());
    EXPECT_EQ(std::fgetc(input.get()), 'x');
}

TEST_F(P4CFrontend, SourceLocationsSurviveNestedParsing) {
    // The target context can be created before the caller activates its own context.
    auto inner = std::make_unique<GTestContext>();
    GTestContext outer;
    AutoCompileContext outerScope(&outer);
    std::istringstream first("const bit<8> x = 1;");
    const auto *program = P4ParserDriver::parse(first, "first.p4");
    ASSERT_NE(program, nullptr);
    const auto &x = program->objects.at(0)->checkedTo<IR::Declaration_Constant>()->name;

    const IR::P4Program *imported = nullptr;
    {
        AutoCompileContext scope(std::move(inner));
        std::istringstream second("const bit<8> y = 2;");
        imported = P4ParserDriver::parse(second, "second.p4");
        ASSERT_NE(imported, nullptr);
    }

    const auto &y = imported->objects.at(0)->checkedTo<IR::Declaration_Constant>()->name;
    EXPECT_EQ(x.srcInfo.getSourceFile(), "first.p4");
    EXPECT_EQ(x.srcInfo.toBriefSourceFragment(), "x");
    EXPECT_EQ(y.srcInfo.getSourceFile(), "second.p4");
    EXPECT_EQ(y.srcInfo.toBriefSourceFragment(), "y");
}

TEST_F(P4CFrontend, ParseWithComments) {
    std::istringstream input("// first\n/* second */\n");
    auto result = P4ParserDriver::parseWithComments(input, "comments.p4");
    ASSERT_NE(result.program, nullptr);
    ASSERT_EQ(result.comments.size(), 2U);
    EXPECT_EQ(result.comments[0].toString(), "// first");
    EXPECT_EQ(result.comments[1].toString(), "/* second */");
    const auto comment = result.comments[1];
    result = {};
    EXPECT_EQ(comment.getSourceInfo().getSourceFile(), "comments.p4");
    EXPECT_EQ(comment.getSourceInfo().toPosition().sourceLine, 2U);
}

TEST_F(P4CFrontend, ParseEmptyStdio) {
    std::unique_ptr<FILE, int (*)(FILE *)> input(std::tmpfile(), &std::fclose);
    ASSERT_NE(input, nullptr);
    const auto *program = P4ParserDriver::parse(input.get(), "empty.p4");
    ASSERT_NE(program, nullptr);
    EXPECT_TRUE(program->objects.empty());
    EXPECT_EQ(errorCount(), 0U);
}

TEST_F(P4CFrontendEnumValidation, Bit) {
    std::string program = P4_SOURCE(R"(
        enum bit<8> FailingExample {
            zero = 0,
            representable = 255,
            unrepresentable = 256
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 1);
    ASSERT_TRUE(errors.contains("unrepresentable = 256"));
}

TEST_F(P4CFrontendEnumValidation, BitNeg) {
    std::string program = P4_SOURCE(R"(
        enum bit<8> FailingExample {
            zero = 0,
            representable = 255,
            unrepresentable = -1
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 1);
    ASSERT_TRUE(errors.contains("unrepresentable = -1"));
}

TEST_F(P4CFrontendEnumValidation, IntPos) {
    std::string program = P4_SOURCE(R"(
        enum int<8> FailingExample {
            representable_p = 127,
            representable_n = -128,
            unrepresentable_p = 128,
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 1);
    ASSERT_TRUE(errors.contains("unrepresentable_p = 128"));
}

TEST_F(P4CFrontendEnumValidation, IntNeg) {
    std::string program = P4_SOURCE(R"(
        enum int<8> FailingExample {
            representable_p = 127,
            representable_n = -128,
            unrepresentable_n = -129
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 1);
    ASSERT_TRUE(errors.contains("unrepresentable_n = -129"));
}

TEST_F(P4CFrontendEnumValidation, TypeDef) {
    std::string program = P4_SOURCE(R"(
        typedef int<7> TD1;
        typedef TD1 TD2;
        typedef TD2 TD3;
        enum TD3 FailingExample {
            representable_p = 63,
            representable_n = -64,
            unrepresentable_p = 64,
            unrepresentable_n = -65,
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 2);
    ASSERT_TRUE(errors.contains("unrepresentable_p = 64"));
    ASSERT_TRUE(errors.contains("unrepresentable_n = -65"));
    std::clog << errors.str();
}

TEST_F(P4CFrontendEnumValidation, ExplicitCast) {
    std::string program = P4_SOURCE(R"(
        enum int<8> FailingExample {
            explicit_cast = (int<8>)-1000
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 0);
}

TEST_F(P4CFrontendEnumValidation, InvalidUnderlyingUnsized) {
    std::string program = P4_SOURCE(R"(
        enum int FailingExample {
            val = 4
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 1);
    ASSERT_TRUE(errors.contains("Illegal type for enum;"));
    ASSERT_TRUE(errors.contains("is unsized integral"));
}

TEST_F(P4CFrontendEnumValidation, InvalidType) {
    std::string program = P4_SOURCE(R"(
        type bit<4> MyBit4;
        enum MyBit4 FailingExample {
            val = 4
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 1);
    ASSERT_TRUE(errors.contains("Illegal type for enum;"));
    ASSERT_TRUE(errors.contains("type-declared types"));
}

// Tests for MoveInitializers
struct P4CFrontendMoveInitializers : P4CFrontend {
    P4CFrontendMoveInitializers() { addPasses({new P4::MoveInitializers()}); }
};

TEST_F(P4CFrontendMoveInitializers, P4ControlSrcInfo) {
    std::string program = P4_SOURCE(R"(
        control m() {
            bool blah = false;
            apply{}
        }
    )");
    const auto *prog = parseAndProcess(program);
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 0);

    // The P4Control->body should have a valid srcInfo if the information
    // is correctly maintained by MoveInitializers.
    const auto *p4prog = prog->to<IR::P4Program>();
    ASSERT_TRUE(p4prog);
    for (const auto *node : p4prog->objects) {
        if (const auto *control = node->to<IR::P4Control>()) {
            ASSERT_TRUE(control->body->srcInfo.isValid());
        }
    }
}

// Tests for default_action checking with invalid header/union literals.
struct P4CFrontendDefaultAction : P4CFrontend {
    P4CFrontendDefaultAction() {
        addPasses({new P4::DoConstantFolding(), new P4::TypeInference(&typeMap, false, false)});
    }

    P4::TypeMap typeMap;
};

TEST_F(P4CFrontendDefaultAction, InvalidHeaderActionArgs) {
    std::string program = P4_SOURCE(R"(
        header h_t {
            bit<8> f;
        }
        header_union hu_t {
            h_t h1;
            h_t h2;
        }
        control C() {
            action a(in h_t h, in hu_t hu) {
            }
            table t {
                actions = {
                    a((h_t) {#}, (hu_t) {#});
                }
                default_action = a((h_t) {#}, (hu_t) {#});
            }
            apply {
                t.apply();
            }
        }
        control proto();
        package top(proto p);
        top(C()) main;
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 0);
}

TEST_F(P4CFrontendDefaultAction, MismatchedInvalidHeaderActionArgs) {
    std::string program = P4_SOURCE(R"(
        header h1_t {
            bit<8> f;
        }
        header h2_t {
            bit<16> f;
        }
        control C() {
            action a(in h1_t h) {
            }
            table t {
                actions = {
                    a((h1_t) {#});
                }
                default_action = a((h2_t) {#});
            }
            apply {
                t.apply();
            }
        }
        control proto();
        package top(proto p);
        top(C()) main;
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    EXPECT_GT(::P4::errorCount(), 0);
}

TEST_F(P4CFrontendEnumValidation, InitializerThatFailsTypeChecking) {
    std::string program = P4_SOURCE(R"(
        enum bit<8> FailingExample {
            a = 0,
            b = (bit<4>)a
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 1);
    ASSERT_TRUE(errors.contains("Cannot cast from"));
}

TEST_F(P4CFrontendEnumValidation, CheckingContinuesAfterInvalidInitializer) {
    std::string program = P4_SOURCE(R"(
        enum bit<8> FailingExample {
            a = 0,
            b = (bit<4>)a,
            unrepresentable = 256
        }
    )");
    RedirectStderr errors;
    const auto *prog = parseAndProcess(program);
    errors.dumpAndReset();
    ASSERT_TRUE(prog);
    ASSERT_EQ(::P4::errorCount(), 2);
    ASSERT_TRUE(errors.contains("unrepresentable = 256"));
}

}  // namespace P4::Test
