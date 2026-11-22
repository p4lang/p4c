// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <unistd.h>

#include <sys/wait.h>

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <string>

#include "gtest/gtest.h"
#include "test/gtest/env.h"

namespace P4::Test {
namespace {

class P4v14StatefulAlu : public ::testing::Test {
 protected:
    void SetUp() override {
        std::string pattern = (std::filesystem::temp_directory_path() / "p4c-salu-XXXXXX").string();
        ASSERT_NE(mkdtemp(pattern.data()), nullptr);
        output = pattern;
    }

    void TearDown() override {
        if (!output.empty()) std::filesystem::remove_all(output);
    }

    void compile(const std::string &name) {
        auto compiler = std::filesystem::path(buildPath) / "p4c";
        auto source =
            std::filesystem::path(sourcePath) / "testdata/p4_16_samples/tofino" / (name + ".p4");
        auto pid = fork();
        ASSERT_NE(pid, -1);
        if (pid == 0) {
            execl(compiler.c_str(), "p4c", "--std", "p4-14", "--target", "tofino", "--arch",
                  "v1model", "-S", "-o", output.c_str(), source.c_str(), nullptr);
            _exit(127);
        }
        int status;
        pid_t waited;
        do {
            waited = waitpid(pid, &status, 0);
        } while (waited == -1 && errno == EINTR);
        ASSERT_EQ(waited, pid);
        ASSERT_TRUE(WIFEXITED(status));
        ASSERT_EQ(WEXITSTATUS(status), 0);

        auto path = output / (name + ".bfa");
        std::ifstream input(path);
        ASSERT_TRUE(input.is_open()) << path;
        assembly.assign(std::istreambuf_iterator<char>(input), {});
    }

    std::filesystem::path output;
    std::string assembly;
};

TEST_F(P4v14StatefulAlu, RegisterInitializer) {
    ASSERT_NO_FATAL_FAILURE(compile("p4-14-register-initializer"));
    std::regex initialValues(R"(initial_value:\s*\{\s*lo:\s*17\s*,\s*hi:\s*42\s*\})");
    EXPECT_TRUE(std::regex_search(assembly, initialValues)) << "Expected initial values (17, 42)";
}

}  // namespace
}  // namespace P4::Test
