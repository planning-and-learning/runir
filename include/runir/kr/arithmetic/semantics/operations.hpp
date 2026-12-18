// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_SEMANTICS_OPERATIONS_HPP_
#define RUNIR_KR_ARITHMETIC_SEMANTICS_OPERATIONS_HPP_

#include "runir/kr/arithmetic/declarations.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::arithmetic
{

// Numerical operands are nonnegative integers; numeric_limits<ygg::uint_t>::max() denotes infinity (an unreachable
// distance, the least value of an empty relation).
constexpr ygg::uint_t apply(ArithmeticOperatorKind operation, ygg::uint_t lhs, ygg::uint_t rhs)
{
    constexpr auto inf = std::numeric_limits<ygg::uint_t>::max();
    switch (operation)
    {
        case ArithmeticOperatorKind::Add:
        {
            if (lhs == inf || rhs == inf)
                return inf;
            const ygg::uint_t result = lhs + rhs;
            return result < lhs ? inf : result;  // clamp overflow to infinity
        }
        case ArithmeticOperatorKind::Sub:
            if (lhs == inf)
                return inf;
            return lhs >= rhs ? lhs - rhs : 0;  // saturate at 0
        case ArithmeticOperatorKind::Mul:
        {
            if (lhs == 0 || rhs == 0)
                return 0;
            if (lhs == inf || rhs == inf)
                return inf;
            const ygg::uint_t result = lhs * rhs;
            return result / lhs != rhs ? inf : result;  // clamp overflow to infinity
        }
        case ArithmeticOperatorKind::Div:
            if (rhs == 0 || lhs == inf)
                return inf;  // division by zero -> infinity
            return lhs / rhs;
        case ArithmeticOperatorKind::Min:
            return std::min(lhs, rhs);
        case ArithmeticOperatorKind::Max:
            return std::max(lhs, rhs);
    }
    throw std::logic_error("arithmetic::apply: an unknown operation.");
}

/// A comparison of two numbers.
constexpr bool apply(ComparisonOperatorKind operation, ygg::uint_t lhs, ygg::uint_t rhs)
{
    switch (operation)
    {
        case ComparisonOperatorKind::Eq:
            return lhs == rhs;
        case ComparisonOperatorKind::Ne:
            return lhs != rhs;
        case ComparisonOperatorKind::Lt:
            return lhs < rhs;
        case ComparisonOperatorKind::Le:
            return lhs <= rhs;
        case ComparisonOperatorKind::Gt:
            return lhs > rhs;
        case ComparisonOperatorKind::Ge:
            return lhs >= rhs;
    }
    throw std::logic_error("arithmetic::apply: an unknown comparison.");
}

}  // namespace runir::kr::arithmetic

#endif
