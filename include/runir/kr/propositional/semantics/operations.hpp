// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SEMANTICS_OPERATIONS_HPP_
#define RUNIR_KR_PROPOSITIONAL_SEMANTICS_OPERATIONS_HPP_

#include "runir/kr/propositional/declarations.hpp"

#include <stdexcept>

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

/// A comparison of two truth values.
constexpr bool apply(ComparisonOperatorKind operation, bool lhs, bool rhs)
{
    switch (operation)
    {
        case ComparisonOperatorKind::Eq:
            return lhs == rhs;
        case ComparisonOperatorKind::Ne:
            return lhs != rhs;
    }
    throw std::logic_error("propositional::apply: an unknown comparison.");
}

}  // namespace runir::kr::propositional

#endif
