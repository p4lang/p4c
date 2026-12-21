// SPDX-FileCopyrightText: 2026 Abhishek Agarwal
//
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <variant>

#include "ir/ir.h"

#include "backends/p4tools/modules/testgen/targets/bmv2/test/gtest_utils.h"
#include "backends/p4tools/modules/testgen/test/gtest_utils.h"
#include "backends/p4tools/modules/testgen/test/small-step/util.h"

namespace P4::P4Tools::Test {

using SmallStepUtil::extractExpr;

namespace {

/// A slice at a run-time offset steps to a four bit slice of the value shifted right by the offset.
TEST_F(Bmv2SmallStepTest, PlusSliceAtRuntimeOffset) {
    const auto test = createBmv2V1modelSmallStepExprTest(R"(
                                               bit<16> f;
                                               bit<8> offset;)",
                                                         "hdr.h.f[hdr.h.offset +: 4]");
    ASSERT_TRUE(test);

    const auto *slice = extractExpr<IR::PlusSlice>(test->getProgram());
    ASSERT_TRUE(slice);

    const auto *progInfo = TestgenTarget::produceProgramInfo(test->getCompilerResult());
    ASSERT_TRUE(progInfo);
    Z3Solver solver;
    ExecutionState state = SmallStepTest::mkState(Body({Return(slice)}));
    SmallStepEvaluator eval(solver, *progInfo);
    auto *successors = eval.step(state);
    ASSERT_EQ(successors->size(), 1U);

    auto body = (*successors)[0].nextState.get().getBody();
    ASSERT_FALSE(body.empty());
    const auto command = body.next();
    body.pop();
    ASSERT_TRUE(body.empty());
    const auto *ret = std::get_if<Return>(&command);
    ASSERT_TRUE(ret != nullptr && ret->expr);

    // Compare with equiv, operator== on IR nodes only compares child pointers.
    const auto *shift = new IR::Shr(slice->e0->type, slice->e0, slice->e1);
    ASSERT_TRUE((*ret->expr)->equiv(*new IR::Slice(shift, 3, 0)));
}

}  // namespace

}  // namespace P4::P4Tools::Test
