/*
 * SPDX-FileCopyrightText: 2022 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_EBPF_TEST_SPEC_H_
#define BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_EBPF_TEST_SPEC_H_

#include <utility>
#include <vector>

#include "backends/p4tools/modules/testgen/lib/test_object.h"

namespace P4::P4Tools::P4Testgen::EBPF {

/// The initial state of an extern, which must be set before the test packet is sent. The C file
/// which implements the extern defines the meaning of the arguments.
class ExternInit : public TestObject {
 public:
    /// A list of argument names and their values.
    using Arguments = std::vector<std::pair<cstring, const IR::Expression *>>;

 private:
    Arguments arguments;

 public:
    explicit ExternInit(Arguments arguments);

    [[nodiscard]] const Arguments &getArguments() const;
    [[nodiscard]] cstring getObjectName() const override;
    [[nodiscard]] const ExternInit *evaluate(const Model &model, bool doComplete) const override;

    DECLARE_TYPEINFO(ExternInit, TestObject);
};

}  // namespace P4::P4Tools::P4Testgen::EBPF

#endif /* BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_EBPF_TEST_SPEC_H_ */
