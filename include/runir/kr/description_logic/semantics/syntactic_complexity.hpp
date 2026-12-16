// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_SYNTACTIC_COMPLEXITY_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_SYNTACTIC_COMPLEXITY_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/record_view.hpp"
#include "runir/kr/description_logic/semantics/call_arguments_view.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/description_logic/semantics/register_values_view.hpp"

#include <concepts>
#include <cstddef>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::description_logic::semantics
{

template<typename Tag, typename C>
    requires runir::kr::description_logic::ConceptConstructorTag<Tag>
std::size_t syntactic_complexity(const urd::index_view<runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, Tag>, C>& view)
{
    if constexpr (requires { view.operand(); })
        return 1 + syntactic_complexity(view.operand());
    else if constexpr (requires {
                           view.left_operand();
                           view.right_operand();
                       })
        return 1 + syntactic_complexity(view.left_operand()) + syntactic_complexity(view.right_operand());
    else if constexpr (requires {
                           view.role();
                           view.qualifier();
                       })
        return 1 + syntactic_complexity(view.role()) + syntactic_complexity(view.qualifier());
    else if constexpr (requires { view.role(); })
        return 1 + syntactic_complexity(view.role());
    else
        return 1;
}

template<typename Tag, typename C>
    requires runir::kr::description_logic::RoleConstructorTag<Tag>
std::size_t syntactic_complexity(const urd::index_view<runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, Tag>, C>& view)
{
    if constexpr (requires { view.operand(); })
        return 1 + syntactic_complexity(view.operand());
    else if constexpr (requires {
                           view.left_operand();
                           view.right_operand();
                       })
        return 1 + syntactic_complexity(view.left_operand()) + syntactic_complexity(view.right_operand());
    else if constexpr (requires {
                           view.role();
                           view.qualifier();
                       })
        return 1 + syntactic_complexity(view.role()) + syntactic_complexity(view.qualifier());
    else
        return 1;
}

}  // namespace runir::kr::description_logic::semantics

#endif
