// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include "frontends/common/parseInput.h"
#include "frontends/common/resolveReferences/referenceMap.h"
#include "frontends/common/resolveReferences/resolveReferences.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "frontends/p4/typeMap.h"
#include "helpers.h"
#include "ir/ir.h"
#include "lib/log.h"
#include "midend/convertEnums.h"
#include "midend/eliminateTuples.h"
#include "midend/flattenUnions.h"
#include "midend/global_copyprop.h"
#include "midend/replaceSelectRange.h"

using namespace P4;

namespace P4::Test {

namespace {

class EnumOn32Bits : public ChooseEnumRepresentation {
    bool convert(const IR::Type_Enum *) const override { return true; }
    unsigned enumSize(unsigned) const override { return 32; }
};

}  // namespace

class P4CMidend : public P4CTest {};

// Unlike issue5862, this keeps the header-union stack in the IR during lowering.
TEST_F(P4CMidend, FlattenHeaderUnionRetainedStackFieldWritePreservesValidity) {
    const auto source = P4_SOURCE(P4Headers::CORE, R"(
        header H { bit<8> x; }
        header_union HU { H a; H b; }
        struct Headers { HU[1] stack; }
        control c(inout Headers h) {
            apply {
                if (h.stack[0].a.isValid()) { h.stack[0].a.x = 8w2; }
                if (h.stack[0].b.isValid()) { h.stack[0].a.x = 8w3; }
            }
        }
    )") +
                        R"(
        package TestPackage<T>(T pipeline);
        TestPackage<c>(c()) main;
    )";
    auto frontend = FrontendTestCase::create(source);
    ASSERT_TRUE(frontend.has_value());

    ReferenceMap refMap;
    TypeMap typeMap;
    FlattenHeaderUnion flatten(&refMap, &typeMap, false);
    const auto *lowered = frontend->program->apply(flatten);
    ASSERT_NE(lowered, nullptr);
    const auto *result = lowered->to<IR::P4Program>();
    ASSERT_NE(result, nullptr);

    class CountValidityCalls : public Inspector {
     public:
        unsigned setValid = 0;
        unsigned setInvalid = 0;

        void postorder(const IR::MethodCallStatement *statement) override {
            const auto *method = statement->methodCall->method->to<IR::Member>();
            if (method == nullptr) return;
            if (method->member == IR::Type_Header::setValid) setValid++;
            if (method->member == IR::Type_Header::setInvalid) setInvalid++;
        }
    } calls;
    result->apply(calls);
    EXPECT_EQ(calls.setValid, 0U);
    EXPECT_EQ(calls.setInvalid, 0U);

    const IR::Type_Struct *headers = nullptr;
    for (const auto *object : result->objects) {
        const auto *type = object->to<IR::Type_Struct>();
        if (type != nullptr && type->name.name == "Headers"_cs) {
            headers = type;
            break;
        }
    }
    ASSERT_NE(headers, nullptr);
    bool hasStack = false;
    bool hasFlattenedStackElement = false;
    for (const auto *field : headers->fields) {
        hasStack |= field->name.name == "stack"_cs;
        hasFlattenedStackElement |= field->name.name == "stack0_a"_cs;
    }
    EXPECT_TRUE(hasStack);
    EXPECT_FALSE(hasFlattenedStackElement);
}

TEST_F(P4CMidend, GlobalCopyPropagationCopyInCopyOut) {
    for (bool named : {false, true}) {
        auto program = P4::parseP4String(std::string(R"(
                extern void copy(out bit<32> destination, in bit<32> source);
                control C(out bit<32> result) {
                    bit<32> value;
                    action a() {
            )") + (named ? "copy(source = value, destination = value);" : "copy(value, value);") +
                                         R"(
                        result = value;
                    }
                    apply {
                        value = 32w7;
                        a();
                    }
                }
            )");
        ASSERT_NE(program, nullptr);
        ASSERT_EQ(errorCount(), 0U);

        ReferenceMap refMap;
        TypeMap typeMap;
        program = program->apply(GlobalCopyPropagation(&refMap, &typeMap));
        ASSERT_NE(program, nullptr);
        ASSERT_EQ(errorCount(), 0U);

        auto control = program->getDeclsByName("C"_cs)->single()->checkedTo<IR::P4Control>();
        auto action = control->controlLocals.getDeclaration("a"_cs)->checkedTo<IR::P4Action>();
        auto call =
            action->body->components.at(0)->checkedTo<IR::MethodCallStatement>()->methodCall;
        EXPECT_TRUE(call->arguments->at(named ? 1 : 0)->expression->is<IR::PathExpression>());
        auto input = call->arguments->at(named ? 0 : 1)->expression->to<IR::Constant>();
        ASSERT_NE(input, nullptr);
        EXPECT_EQ(input->asInt(), 7);
        auto assignment = action->body->components.at(1)->checkedTo<IR::AssignmentStatement>();
        EXPECT_TRUE(assignment->right->is<IR::PathExpression>());

        program = program->apply(TypeChecking(&refMap, &typeMap, true));
        ASSERT_NE(program, nullptr);
        EXPECT_EQ(errorCount(), 0U);
    }
}

// test various way of using enum
TEST_F(P4CMidend, convertEnums_pass) {
    std::string program = P4_SOURCE(R"(
        enum E { A, B, C, D };
        const bool a = E.A == E.B;
        extern C { C(E e); }
        control m() { C(E.A) ctr; apply{} }
    )");
    auto pgm = P4::parseP4String(program);
    ASSERT_TRUE(pgm != nullptr && ::P4::errorCount() == 0);

    // Example to enable logging in source
    // Log::addDebugSpec("convertEnums:0");
    ReferenceMap refMap;
    TypeMap typeMap;
    auto convertEnums = new P4::ConvertEnums(&typeMap, new EnumOn32Bits());
    PassManager passes = {convertEnums};
    pgm = pgm->apply(passes);
    ASSERT_TRUE(pgm != nullptr && errorCount() == 0);
}

TEST_F(P4CMidend, convertEnums_used_before_declare) {
    std::string program = P4_SOURCE(R"(
        const bool a = E.A == E.B;
        enum E { A, B, C, D };
    )");
    P4CContext::get().options().langVersion = CompilerOptions::FrontendVersion::P4_16;
    auto pgm = P4::parseP4String(program);
    ASSERT_TRUE(pgm && ::P4::errorCount() == 0);

    ReferenceMap refMap;
    TypeMap typeMap;
    auto convertEnums = new P4::ConvertEnums(&typeMap, new EnumOn32Bits());
    PassManager passes = {convertEnums};
    pgm = pgm->apply(passes);
    // use enum before declaration should fail
    ASSERT_GT(::P4::errorCount(), 0U);
}

// use enumMap in convertEnums directly
TEST_F(P4CMidend, getEnumMapping) {
    std::string program = P4_SOURCE(R"(
        enum E { A, B, C, D };
        const bool a = E.A == E.B;
    )");
    auto pgm = P4::parseP4String(program);
    ASSERT_TRUE(pgm != nullptr);

    ReferenceMap refMap;
    TypeMap typeMap;
    P4::ConvertEnums::EnumMapping enumMap;
    auto convertEnums = new P4::ConvertEnums(&typeMap, new EnumOn32Bits());
    PassManager passes_ = {convertEnums};
    auto result = pgm->apply(passes_);
    ASSERT_TRUE(result != nullptr && ::P4::errorCount() == 0);

    enumMap = convertEnums->getEnumMapping();
    ASSERT_EQ(enumMap.size(), (unsigned long)1);
}

class CollectRangesAndMasks : public Inspector {
 public:
    std::vector<const IR::Range *> ranges;
    std::vector<const IR::Mask *> masks;

    bool preorder(const IR::Range *r) override {
        ranges.emplace_back(r);
        return true;
    }

    bool preorder(const IR::Mask *m) override {
        masks.emplace_back(m);
        return true;
    }
};

using Bound = std::pair<int, int>;
using Mask = std::pair<int, int>;

// note: the callback is used so that SCOPED_TRACE is able to add additional
// information visible even if the tests in the callback fail
template <typename T = uint16_t, typename ExtraTests>
static void testReplaceSelectRange(std::vector<Bound> ranges, ExtraTests extraTests) {
    static_assert(std::is_same<T, uint16_t>::value || std::is_same<T, int16_t>::value,
                  "only uint16_t and int16_t can be used as template argument "
                  "of testReplaceSelectRange");
    std::stringstream code;
    code << R"(
        struct bs {
            )"
         << (std::is_signed<T>::value ? "int" : "bit") << R"(<16> x;
        }

        parser p(in bs b, out bool matches)
        {
            state start
            {
                transition select(b.x) {)";
    code << '\n';

    for (auto p : ranges) {
        code << std::string(20, ' ') << p.first << ".." << p.second << " : next;\n";
    }
    code << R"(                }
            }
            state next { }
        }
    )";
    auto codeStr = code.str();
    SCOPED_TRACE(codeStr);
    std::string program = P4_SOURCE(codeStr.c_str());
    auto pgm = P4::parseP4String(program);
    ASSERT_TRUE(pgm != nullptr);

    ReferenceMap refMap;
    TypeMap typeMap;

    PassManager passes_ = {
        new P4::ResolveReferences(&refMap), new P4::TypeInference(&typeMap, false),
        // properly set types for compound expressions
        new P4::TypeChecking(&refMap, &typeMap, true), new P4::ReplaceSelectRange()};
    auto result = pgm->apply(passes_);
    ASSERT_TRUE(result != nullptr);
    ASSERT_EQ(::P4::errorCount(), 0u);

    CollectRangesAndMasks collect;
    result->apply(collect);
    ASSERT_FALSE(collect.masks.empty());

    std::vector<Mask> maskVals;
    std::stringstream masksStr("masks: ");
    for (auto mask : collect.masks) {
        auto left = mask->left->to<IR::Constant>();
        ASSERT_TRUE(left != nullptr);
        auto right = mask->right->to<IR::Constant>();
        ASSERT_TRUE(right != nullptr);
        maskVals.emplace_back(unsigned(left->value), unsigned(right->value));
        masksStr << std::hex << "0x" << left->value << " &&& 0x" << right->value << "; ";
    }
    SCOPED_TRACE(masksStr.str());

    int lo = std::numeric_limits<T>::min();
    int hi = std::numeric_limits<T>::max();
    for (int i = lo; i <= hi; ++i) {
        bool inRange = std::any_of(ranges.begin(), ranges.end(),
                                   [=](Bound b) { return b.first <= i && i <= b.second; });

        bool inMask = std::any_of(maskVals.begin(), maskVals.end(),
                                  [=](Mask m) { return (i & m.second) == (m.first & m.second); });
        ASSERT_EQ(inRange, inMask) << "value " << i;
    }

    ASSERT_EQ(collect.ranges.size(), 0u);

    extraTests(collect);
}

// test that 0..X ranges are replaced efficienlty by masks
TEST_F(P4CMidend, replaceSelectRangeZero1) {
    testReplaceSelectRange({{0, 255}}, [](CollectRangesAndMasks collect) {
        ASSERT_EQ(collect.masks.size(), 1u);  // 0 &&& 0xff00
    });
}

TEST_F(P4CMidend, replaceSelectRangeZero2) {
    testReplaceSelectRange({{0, 254}}, [](CollectRangesAndMasks collect) {
        /*  0x00 &&& 0xff80
            0x80 &&& 0xffc0
            0xc0 &&& 0xffe0
            0xe0 &&& 0xfff0
            0xf0 &&& 0xfff8
            0xf8 &&& 0xfffc
            0xfc &&& 0xfffe
            0xfe &&& 0xffff */
        ASSERT_EQ(collect.masks.size(), 8u);
    });
}

TEST_F(P4CMidend, replaceSelectRangeZero3) {
    testReplaceSelectRange({{0, 256}}, [](CollectRangesAndMasks collect) {
        ASSERT_EQ(collect.masks.size(), 2u);  // 0 &&& 0xff00 + 0x0100 &&& 0xffff
    });
}

TEST_F(P4CMidend, replaceSelectRangeZero4) {
    testReplaceSelectRange({{0, 63 | 256}}, [](CollectRangesAndMasks collect) {
        ASSERT_EQ(collect.masks.size(), 2u);  // 0 &&& 0xff00 + 0x0100 &&& 0xffc0
    });
}

TEST_F(P4CMidend, replaceSelectRangeZero5) {
    testReplaceSelectRange(
        {{0, 1235}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 5u); });
}

TEST_F(P4CMidend, replaceSelectRangeZero6) {
    testReplaceSelectRange(
        {{0, 65535}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 1u); });
}

TEST_F(P4CMidend, replaceSelectRangeZero7) {
    testReplaceSelectRange(
        {{0, 0}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 1u); });
}

TEST_F(P4CMidend, replaceSelectRangeZero8) {
    testReplaceSelectRange(
        {{0, 1}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 1u); });
}

TEST_F(P4CMidend, replaceSelectRange1) {
    testReplaceSelectRange(
        {{16, 255}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 4u); });
}

TEST_F(P4CMidend, replaceSelectRange2) {
    testReplaceSelectRange(
        {{20, 319}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 6u); });
}

TEST_F(P4CMidend, replaceSelectRangeSigned1) {
    testReplaceSelectRange<int16_t>(
        {{-4, 3}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 2u); });
}

TEST_F(P4CMidend, replaceSelectRangeSigned2) {
    testReplaceSelectRange<int16_t>(
        {{-256, 3}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 2u); });
}

TEST_F(P4CMidend, replaceSelectRangeSigned3) {
    testReplaceSelectRange<int16_t>(
        {{-256, 0}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 2u); });
}

TEST_F(P4CMidend, replaceSelectRangeSigned4) {
    testReplaceSelectRange<int16_t>(
        {{-256, -1}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 1u); });
}

TEST_F(P4CMidend, replaceSelectRangeSigned5) {
    testReplaceSelectRange<int16_t>(
        {{0, 15}}, [](CollectRangesAndMasks collect) { ASSERT_EQ(collect.masks.size(), 1u); });
}

// EliminateTuples replaces tuples of type variables in generic extern methods, and the calls
// still type check.
TEST_F(P4CMidend, EliminateTuplesGenericExternMethod) {
    auto program = P4::parseP4String(R"(
        extern Pair<T> {
            Pair();
            tuple<T, T> get(in T x);
            void set(in tuple<T, T> value);
            void setNested(in tuple<T, tuple<T, T>> value);
        }
        control c(inout bit<8> a, inout bit<8> b) {
            Pair<bit<8>>() p;
            apply {
                tuple<bit<8>, bit<8>> r = p.get(a);
                p.set(r);
                p.set({ b, a });
                p.setNested({ a, r });
                // A concrete tuple with the same shape as the setNested argument.
                tuple<bit<8>, tuple<bit<8>, bit<8>>> n = { a, { b, a } };
                a = r[0] + n[1][0];
                b = r[1] + n[0];
            }
        }
    )");
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(errorCount(), 0U);

    TypeMap typeMap;
    program = program->apply(EliminateTuples(&typeMap));
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(errorCount(), 0U);

    struct CountTypes : public Inspector {
        size_t tuples = 0;
        size_t specializedStructs = 0;
        void postorder(const IR::Type_BaseList *) override { tuples++; }
        void postorder(const IR::Type_Specialized *type) override {
            if (type->baseType->path->name.name.startsWith("tuple")) specializedStructs++;
        }
    } counts;
    program->apply(counts);
    EXPECT_EQ(counts.tuples, 0U);

    // The extern methods use specialized generic structs.
    auto pair = program->getDeclsByName("Pair"_cs)->single()->checkedTo<IR::Type_Extern>();
    auto get = pair->lookupMethod(
        "get"_cs, new IR::Vector<IR::Argument>({new IR::Argument(new IR::Constant(1))}));
    ASSERT_NE(get, nullptr);
    EXPECT_TRUE(get->type->returnType->is<IR::Type_Specialized>());

    // The control uses concrete structs only.
    auto control = program->getDeclsByName("c"_cs)->single()->checkedTo<IR::P4Control>();
    CountTypes controlCounts;
    control->apply(controlCounts);
    EXPECT_EQ(controlCounts.specializedStructs, 0U);

    ReferenceMap refMap;
    program = program->apply(TypeChecking(&refMap, &typeMap, true));
    ASSERT_NE(program, nullptr);
    EXPECT_EQ(errorCount(), 0U);
}

// EliminateTuples replaces a tuple without type variables with a plain struct, also inside a
// generic declaration, if no generic tuple has the same shape.
TEST_F(P4CMidend, EliminateTuplesConcreteTupleShapes) {
    auto program = P4::parseP4String(R"(
        struct S<T> {
            T value;
            tuple<bit<8>, bool, bit<4>> flags;
        }
        extern Pair<T> {
            Pair();
            tuple<T, T> get(in T x);
        }
        control c(inout bit<8> a) {
            Pair<bit<8>>() p;
            apply {
                tuple<bit<8>, bool, bit<4>> t = { a, false, 4w2 };
                S<bit<8>> s;
                s.flags = t;
                a = s.flags[0] + t[0];
            }
        }
    )");
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(errorCount(), 0U);

    TypeMap typeMap;
    program = program->apply(EliminateTuples(&typeMap));
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(errorCount(), 0U);

    // Only the shape of tuple<T, T> is generic.
    size_t genericStructs = 0;
    size_t threeFieldStructs = 0;
    for (const auto *object : program->objects) {
        const auto *st = object->to<IR::Type_Struct>();
        if (st == nullptr || !st->name.name.startsWith("tuple")) continue;
        if (!st->typeParameters->empty()) genericStructs++;
        if (st->fields.size() == 3) {
            EXPECT_TRUE(st->typeParameters->empty()) << st;
            threeFieldStructs++;
        }
    }
    EXPECT_EQ(genericStructs, 1U);
    EXPECT_GE(threeFieldStructs, 1U);
}

TEST_F(P4CMidend, EliminateTuplesGenericSignatures) {
    auto program = P4::parseP4String(R"(
        extern Pair<T> {
            Pair(tuple<T, T> init);
            void read(out tuple<T, T> value);
            tuple<U, U> swap<U>(in tuple<U, U> value);
        }
        extern tuple<T> wrap<T>(in T x);
        parser P<M>(in tuple<M, M, M> m);
        control C<M>(in tuple<M, M, M, M> m);
        package top<M>(C<M> c);

        control c(in tuple<bit<8>, bit<8>, bit<8>, bit<8>> m) {
            Pair<bit<8>>({ 8w1, 8w2 }) pair;
            apply {
                tuple<bit<8>, bit<8>> r;
                pair.read(r);
                tuple<bit<16>, bit<16>> s = pair.swap({ 16w1, 16w2 });
                tuple<bit<8>> w = wrap(m[0]);
            }
        }
        top(c()) main;
    )");
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(errorCount(), 0U);

    TypeMap typeMap;
    program = program->apply(EliminateTuples(&typeMap));
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(errorCount(), 0U);

    struct CountTuples : public Inspector {
        size_t tuples = 0;
        void postorder(const IR::Type_BaseList *) override { tuples++; }
    } counts;
    program->apply(counts);
    EXPECT_EQ(counts.tuples, 0U);

    ReferenceMap refMap;
    program = program->apply(TypeChecking(&refMap, &typeMap, true));
    ASSERT_NE(program, nullptr);
    EXPECT_EQ(errorCount(), 0U);
}

}  // namespace P4::Test
