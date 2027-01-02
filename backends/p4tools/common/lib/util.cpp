// SPDX-FileCopyrightText: 2022 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "backends/p4tools/common/lib/util.h"

#include <bit>
#include <chrono>  // NOLINT cpplint throws a warning because Google has a similar library...
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <numeric>
#include <optional>

#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_int/add.hpp>
#include <boost/multiprecision/detail/et_ops.hpp>
#include <boost/multiprecision/number.hpp>

#include "ir/id.h"
#include "ir/irutils.h"
#include "ir/vector.h"
#include "lib/exceptions.h"
#include "lib/null.h"

namespace P4::P4Tools {

/* =========================================================================================
 *  Seeds, timestamps, randomness.
 * ========================================================================================= */

std::optional<uint32_t> Utils::currentSeed = std::nullopt;

std::mt19937 Utils::rng(0);

std::string Utils::getTimeStamp() {
    // get current time
    auto now = std::chrono::system_clock::now();
    // get number of milliseconds for the current second
    // (remainder after division into seconds)
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    // convert to std::time_t in order to convert to std::tm (broken time)
    auto timer = std::chrono::system_clock::to_time_t(now);
    // convert to broken time
    std::tm *bt = std::localtime(&timer);
    CHECK_NULL(bt);
    std::stringstream oss;
    oss << std::put_time(bt, "%Y-%m-%d-%H:%M:%S");  // HH:MM:SS
    oss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

void Utils::setRandomSeed(int seed) {
    if (currentSeed.has_value()) {
        BUG("Seed already initialized with %1%.", currentSeed.value());
    }
    currentSeed = seed;
    rng.seed(seed);
}

std::optional<uint32_t> Utils::getCurrentSeed() { return currentSeed; }

uint64_t Utils::getRandInt(uint64_t max) {
    if (!currentSeed) {
        return 0;
    }
    std::uniform_int_distribution<uint64_t> dist(0, max);
    return dist(rng);
}

int64_t Utils::getRandInt(int64_t min, int64_t max) {
    std::uniform_int_distribution<int64_t> distribution(min, max);
    return distribution(rng);
}

int64_t Utils::getRandInt(const std::vector<int64_t> &percent) {
    const auto sum = std::accumulate(percent.begin(), percent.end(), int64_t{0});

    // Do not pick zero since that conflicts with zero percentage values.
    auto randNum = getRandInt(1, sum);
    int ret = 0;

    int64_t retSum = 0;
    for (auto i : percent) {
        retSum += i;
        if (retSum >= randNum) {
            break;
        }
        ret = ret + 1;
    }
    return ret;
}

big_int Utils::getRandBigInt(const big_int &max) { return getRandBigInt(0, max); }

big_int Utils::getRandBigInt(const big_int &min, const big_int &max) {
    if (!currentSeed) {
        return 0;
    }
    BUG_CHECK(min <= max, "Invalid random integer range [%1%, %2%]", min, max);
    const big_int range = max - min;
    if (range == 0) {
        return min;
    }

    // Generate enough random bits to cover the range, then reject out-of-range
    // values. Reducing modulo the range would bias non-power-of-two intervals.
    // Use the engine word size.
    using RngResult = decltype(rng)::result_type;
    constexpr auto rngBits = static_cast<unsigned>(std::bit_width(decltype(rng)::max()));
    const unsigned bits = boost::multiprecision::msb(range) + 1;
    big_int value;
    do {
        value = 0;
        for (unsigned offset = 0; offset < bits;) {
            const unsigned chunkBits = std::min(rngBits, bits - offset);
            const auto chunk = static_cast<RngResult>(rng()) >> (rngBits - chunkBits);
            value |= big_int(chunk) << offset;
            offset += chunkBits;
        }
    } while (value > range);
    return min + value;
}

const IR::Constant *Utils::getRandConstantForWidth(int bitWidth) {
    auto maxVal = IR::getMaxBvVal(bitWidth);
    auto randInt = Utils::getRandBigInt(maxVal);
    const IR::Type *constType = IR::Type_Bits::get(bitWidth);
    return IR::Constant::get(constType, randInt);
}

const IR::Constant *Utils::getRandConstantForType(const IR::Type_Bits *type) {
    auto maxVal = IR::getMaxBvVal(type->width_bits());
    auto randInt = Utils::getRandBigInt(maxVal);
    return IR::Constant::get(type, randInt);
}

/* =========================================================================================
 *  Other.
 * ========================================================================================= */

const IR::MethodCallExpression *Utils::generateInternalMethodCall(
    std::string_view methodName, const std::vector<const IR::Expression *> &argVector,
    const IR::Type *returnType, const IR::ParameterList *paramList) {
    auto *args = new IR::Vector<IR::Argument>();
    for (const auto *expr : argVector) {
        args->push_back(new IR::Argument(expr));
    }
    cstring name(methodName);
    return new IR::MethodCallExpression(
        returnType,
        new IR::Member(new IR::Type_Method(paramList, name),
                       new IR::PathExpression(new IR::Type_Extern("*"), new IR::Path("*")), name),
        args);
}

std::vector<const IR::Type_Declaration *> argumentsToTypeDeclarations(
    const IR::IGeneralNamespace *ns, const IR::Vector<IR::Argument> *inputArgs) {
    std::vector<const IR::Type_Declaration *> resultDecls;
    for (const IR::Argument *arg : *inputArgs) {
        const IR::Expression *expr = arg->expression;

        const IR::Type_Declaration *declType = nullptr;

        if (const auto *ctorCall = expr->to<IR::ConstructorCallExpression>()) {
            const auto *constructedTypeName = ctorCall->constructedType->checkedTo<IR::Type_Name>();
            // Find the corresponding type declaration in the top-level namespace.
            declType =
                findProgramDecl(ns, constructedTypeName->path)->checkedTo<IR::Type_Declaration>();
        } else if (const auto *pathExpr = expr->to<IR::PathExpression>()) {
            // Look up the path expression in the top-level namespace and expect to find a
            // declaration instance.
            const auto *declInstance =
                findProgramDecl(ns, pathExpr->path)->checkedTo<IR::Declaration_Instance>();
            declType = declInstance->type->checkedTo<IR::Type_Declaration>();
        } else {
            BUG("Unexpected main-declaration argument node type: %1%", expr->node_type_name());
        }

        // The constructor's parameter list should be empty, since the compiler should have
        // substituted the constructor arguments for us.
        if (const auto *iApply = declType->to<IR::IContainer>()) {
            const IR::ParameterList *ctorParams = iApply->getConstructorParameters();
            BUG_CHECK(ctorParams->empty(), "Compiler did not eliminate constructor parameters: %1%",
                      ctorParams);
        } else {
            BUG("Does not instantiate an IContainer: %1%", expr);
        }

        resultDecls.emplace_back(declType);
    }
    return resultDecls;
}

const IR::IDeclaration *findProgramDecl(const IR::IGeneralNamespace *ns, const IR::Path *path) {
    auto name = path->name.name;
    const IR::IDeclaration *decl = ns->getDeclsByName(name)->singleOrDefault();
    if (decl != nullptr) {
        return decl;
    }
    BUG("Variable %1% not found in the available namespaces.", path);
}

const IR::IDeclaration *findProgramDecl(const IR::IGeneralNamespace *ns,
                                        const IR::PathExpression *pathExpr) {
    return findProgramDecl(ns, pathExpr->path);
}

const IR::Type_Declaration *resolveProgramType(const IR::IGeneralNamespace *ns,
                                               const IR::Type_Name *type) {
    const IR::Path *path = type->path;
    const auto *decl = findProgramDecl(ns, path)->to<IR::Type_Declaration>();
    BUG_CHECK(decl, "Not a type: %1%", path);
    return decl;
}

}  // namespace P4::P4Tools
