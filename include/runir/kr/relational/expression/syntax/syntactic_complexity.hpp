// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_SYNTACTIC_COMPLEXITY_HPP_

#include "runir/kr/relational/expression/syntax/query_view.hpp"

#include <cstddef>

namespace runir::kr::relational::expression
{

/// The syntactic complexity of a query: 1 plus its operands'. A leaf counts 1, an input too (the feature bound to it
/// is not part of the expression).
template<typename Tag, typename C>
std::size_t syntactic_complexity(const urd::index_view<Query<Tag>, C>& view)
{
    if constexpr (requires { view.args(); })
    {
        auto result = std::size_t { 1 };
        for (const auto arg : view.args())
            result += syntactic_complexity(arg);
        return result;
    }
    else if constexpr (requires { view.operand(); })
        return 1 + syntactic_complexity(view.operand());
    else if constexpr (requires {
                           view.left_operand();
                           view.right_operand();
                       })
        return 1 + syntactic_complexity(view.left_operand()) + syntactic_complexity(view.right_operand());
    else
        return 1;
}

}  // namespace runir::kr::relational::expression

#endif
