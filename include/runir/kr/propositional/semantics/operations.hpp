// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SEMANTICS_OPERATIONS_HPP_
#define RUNIR_KR_PROPOSITIONAL_SEMANTICS_OPERATIONS_HPP_

#include "runir/kr/propositional/declarations.hpp"

#include <stdexcept>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::propositional
{

/// The truth value of a binary connective.
constexpr bool apply(LogicalOperatorKind operation, bool lhs, bool rhs)
{
    switch (operation)
    {
        case LogicalOperatorKind::And:
            return lhs && rhs;
        case LogicalOperatorKind::Or:
            return lhs || rhs;
    }
    throw std::logic_error("propositional::apply: an unknown connective.");
}

/// A comparison of two values (truth values compare as 0 and 1).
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
    throw std::logic_error("propositional::apply: an unknown comparison.");
}

}  // namespace runir::kr::propositional

#endif
