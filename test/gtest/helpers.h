/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef TEST_GTEST_HELPERS_H_
#define TEST_GTEST_HELPERS_H_

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <string>

#include "frontends/common/options.h"
#include "frontends/p4/parseAnnotations.h"

namespace P4::IR {
class P4Program;
}  // namespace P4::IR

namespace P4 {
class FrontEndPolicy;
}  // namespace P4

/// Specifies which standard headers should be included by a GTest.
enum class P4Headers {
    NONE,     // No headers.
    CORE,     // Just core.p4.
    V1MODEL,  // Both core.p4 and v1model.p4.
    PSA,      // Both core.p4 and psa.p4
    PNA       // Both core.p4 and pna.p4
};

namespace P4::TestDetail {

/**
 * Transforms the P4 program (or program fragment) in @rawSource to turn it into
 * a complete program and make it more suitable for debugging.
 *
 * @param file  The __FILE__ at which @rawSource is defined; used along with
 *              @line to improve compiler error messages.
 * @param line  The __LINE__ at which @rawSource is defined.
 * @param headers  Specifies any standard headers that should be prepended to
 *                 @rawSource to make a complete P4 program.
 * @param rawSource  A P4 program or program fragment. Callers will normally
 *                   find it convenient to specify this as a raw string.
 * @return the transformed P4 program.
 */
std::string makeP4Source(const char *file, unsigned line, const char *headers,
                         const char *rawSource);
std::string makeP4Source(const char *file, unsigned line, P4Headers headers, const char *rawSource);

/// An overload of makeP4Source which doesn't prepend any headers; equivalent to
/// `makeP4Source(file, line, P4Headers::NONE, rawSource);`.
std::string makeP4Source(const char *file, unsigned line, const char *rawSource);

}  // namespace P4::TestDetail

// A macro which should be used by unit tests to define P4 source code. It adds
// additional information to the source code to aid in debugging; see
// makeP4Source for more information and parameter details.
#define P4_SOURCE(...) P4::TestDetail::makeP4Source(__FILE__, __LINE__, __VA_ARGS__)

namespace P4 {

class P4CTestEnvironment {
    // XXX(seth): Ideally this would be a ::testing::Environment subclass, but
    // if you register a global test environment with GTest it tries to tear it
    // down in an atexit() handler, and in some configurations libgc does the
    // same, resulting in a double delete that's not easy to resolve cleanly.
 public:
    /// @return the global instance of P4CTestEnvironment.
    static P4CTestEnvironment *get();

    static std::string readHeader(const char *filename, bool preprocess = false,
                                  const char *macro = nullptr, int macro_val = 1);

    /// @return a string containing the "core.p4" P4 standard header.
    const std::string &coreP4() const { return _coreP4; }

    /// @return a string containing the "v1model.p4" P4 standard header.
    const std::string &v1Model() const { return _v1Model; }

    /// @return a string containing the "psa.p4" P4 standard header.
    const std::string &psaP4() const { return _psaP4; }

    /// @return a string containing the "pna.p4" P4 standard header, with the
    /// "core.p4" it includes.
    const std::string &pnaP4() const { return _pnaP4; }

    /// @return the path to the P4C project root.
    static std::filesystem::path getProjectRoot();

 private:
    P4CTestEnvironment();

    std::string _coreP4;
    std::string _v1Model;
    std::string _psaP4;
    std::string _pnaP4;
};

using GTestContext = P4CContextWithOptions<CompilerOptions>;

}  // namespace P4

namespace P4::Test {

/// A test fixture base class that automatically creates a new compilation
/// context for the test to run in.
class P4CTest : public ::testing::Test {
 public:
    P4CTest() : autoGTestContext(std::make_unique<GTestContext>(GTestContext::get())) {}

 private:
    AutoCompileContext autoGTestContext;
};

struct FrontendTestCase {
    static const CompilerOptions::FrontendVersion defaultVersion =
        CompilerOptions::FrontendVersion::P4_16;

    /// Create a test case that only requires the frontend to run. If policy is nullptr the default
    /// FrontEndPolicy is used.
    static std::optional<FrontendTestCase> create(
        const std::string &source, CompilerOptions::FrontendVersion langVersion = defaultVersion,
        P4::FrontEndPolicy *policy = nullptr);

    static std::optional<FrontendTestCase> create(const std::string &source,
                                                  P4::FrontEndPolicy *policy) {
        return create(source, defaultVersion, policy);
    }

    /// The output of the frontend.
    IR::Ptr<IR::P4Program> program;
};

/// Redirects std::cerr temporarily
struct RedirectStderr {
    RedirectStderr() : old(std::cerr.rdbuf(stream.rdbuf())) {}
    ~RedirectStderr() { reset(); }

    std::string str() { return stream.str(); }

    bool contains(std::string other) { return stream.str().find(other) != std::string::npos; }

    void reset() {
        if (old) {
            std::cerr.rdbuf(old);
        }
        old = nullptr;
    }

    void dumpAndReset() {
        reset();
        std::cerr << stream.str();
    }

 private:
    std::stringstream stream;
    std::streambuf *old = nullptr;
};

}  // namespace P4::Test

#endif /* TEST_GTEST_HELPERS_H_ */
