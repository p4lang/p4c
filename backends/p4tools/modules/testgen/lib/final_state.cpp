// SPDX-FileCopyrightText: 2022 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "backends/p4tools/modules/testgen/lib/final_state.h"

#include <list>
#include <utility>
#include <variant>
#include <vector>

#include "backends/p4tools/common/lib/model.h"
#include "backends/p4tools/common/lib/symbolic_env.h"
#include "backends/p4tools/common/lib/trace_event.h"
#include "backends/p4tools/common/lib/util.h"
#include "frontends/p4/optimizeExpressions.h"
#include "ir/ir.h"
#include "ir/irutils.h"
#include "ir/solver.h"
#include "lib/error.h"
#include "lib/null.h"

#include "backends/p4tools/modules/testgen/lib/execution_state.h"
#include "backends/p4tools/modules/testgen/lib/packet_vars.h"

namespace P4::P4Tools::P4Testgen {

FinalState::FinalState(AbstractSolver &solver, const ExecutionState &finalState)
    : solver(solver), state(finalState), finalModel(solver.getSymbolicMapping()) {
    calculatePayload(finalState, finalModel);
    for (const auto &event : finalState.getTrace()) {
        trace.emplace_back(*event.get().evaluate(finalModel, true));
    }
}

FinalState::FinalState(AbstractSolver &solver, const ExecutionState &finalState, Model model)
    : solver(solver), state(finalState), finalModel(std::move(model)) {
    for (const auto &event : finalState.getTrace()) {
        trace.emplace_back(*event.get().evaluate(finalModel, true));
    }
}

void FinalState::calculatePayload(const ExecutionState &executionState, Model &evaluatedModel) {
    const auto &packetBitSizeVar = ExecutionState::getInputPacketSizeVar();
    const auto *payloadSizeConst = evaluatedModel.evaluate(packetBitSizeVar, true);
    int calculatedPacketSize = IR::getIntFromLiteral(payloadSizeConst);
    const auto *inputPacketExpr = executionState.getInputPacket();
    int payloadSize = calculatedPacketSize - inputPacketExpr->type->width_bits();
    if (payloadSize > 0) {
        const auto *payloadType = IR::Type_Bits::get(payloadSize);
        const IR::Expression *payloadExpr = evaluatedModel.get(&PacketVars::PAYLOAD_SYMBOL, false);
        if (payloadExpr == nullptr) {
            payloadExpr = Utils::getRandConstantForType(payloadType);
            evaluatedModel.set(&PacketVars::PAYLOAD_SYMBOL, payloadExpr);
        }
    }
}

std::optional<FinalState> FinalState::computeConcolicState(
    const ConcolicVariableMap &resolvedConcolicVariables) const {
    std::vector<const Constraint *> asserts = state.get().getPathConstraint();

    for (const auto &resolvedConcolicVariable : resolvedConcolicVariables) {
        const auto &concolicVariable = resolvedConcolicVariable.first;
        const auto *concolicAssignment = resolvedConcolicVariable.second;
        const IR::Expression *pathConstraint = nullptr;
        // We need to differentiate between state variables and expressions here.
        if (std::holds_alternative<IR::ConcolicVariable>(concolicVariable)) {
            pathConstraint = new IR::Equ(std::get<IR::ConcolicVariable>(concolicVariable).clone(),
                                         concolicAssignment);
        } else if (std::holds_alternative<const IR::Expression *>(concolicVariable)) {
            pathConstraint =
                new IR::Equ(std::get<const IR::Expression *>(concolicVariable), concolicAssignment);
        }
        CHECK_NULL(pathConstraint);
        pathConstraint = state.get().getSymbolicEnv().subst(pathConstraint);
        pathConstraint = P4::optimizeExpression(pathConstraint);
        asserts.push_back(pathConstraint);
    }
    // The payload was generated for this packet size, so the size must not change.
    const auto *sizeVar = ExecutionState::getInputPacketSizeVar();
    asserts.push_back(new IR::Equ(sizeVar, finalModel.evaluate(sizeVar, true)));
    auto solverResult = solver.get().checkSat(asserts);
    if (!solverResult) {
        warning("Timed out trying to solve this concolic execution path.");
        return std::nullopt;
    }

    if (!*solverResult) {
        warning("Concolic constraints for this path are unsatisfiable.");
        return std::nullopt;
    }
    Model model(solver.get().getSymbolicMapping());
    // Keep derived variables that the solver did not recompute.
    model.mergeMap(finalModel.getSymbolicMap());
    return FinalState(solver, state, std::move(model));
}

const Model &FinalState::getFinalModel() const { return finalModel; }

AbstractSolver &FinalState::getSolver() const { return solver; }

const ExecutionState *FinalState::getExecutionState() const { return &state.get(); }

const std::vector<std::reference_wrapper<const TraceEvent>> *FinalState::getTraces() const {
    return &trace;
}

const P4::Coverage::CoverageSet &FinalState::getVisited() const { return state.get().getVisited(); }
}  // namespace P4::P4Tools::P4Testgen
