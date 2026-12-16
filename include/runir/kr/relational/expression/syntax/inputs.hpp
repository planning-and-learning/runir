// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_INPUTS_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_INPUTS_HPP_

#include "runir/kr/relational/expression/syntax/query_view.hpp"

#include <variant>

namespace runir::kr::relational::expression
{

/// Calls `visit(input)` with each input of a query (a view of Query<Tag> for an input tag), in its operands' order;
/// a shared subquery's inputs as often as it occurs.
template<typename C, typename Visit>
void for_each_input(urd::index_view<Query<>, C> query, Visit&& visit)
{
    std::visit(
        [&]<typename Tag>(urd::index_view<Query<Tag>, C> concrete)
        {
            if constexpr (QueryInputTag<Tag>)
                visit(concrete);
            else if constexpr (requires { concrete.args(); })
            {
                for (const auto arg : concrete.args())
                    for_each_input(arg, visit);
            }
            else if constexpr (requires { concrete.left_operand(); })
            {
                for_each_input(concrete.left_operand(), visit);
                for_each_input(concrete.right_operand(), visit);
            }
            else if constexpr (requires { concrete.operand(); })
                for_each_input(concrete.operand(), visit);
        },
        query.variant());
}

}  // namespace runir::kr::relational::expression

#endif
