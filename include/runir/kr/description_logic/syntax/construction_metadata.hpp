// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONSTRUCTION_METADATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONSTRUCTION_METADATA_HPP_

#include "runir/kr/description_logic/syntax/constructor_data.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"

#include <algorithm>
#include <boost/mp11.hpp>
#include <concepts>
#include <variant>

namespace runir::kr::description_logic::detail
{

// Static means constant for a fixed task, including its goal and object universe.
template<template<typename...> typename Expression, typename... Args, typename C>
bool infer_is_static(urd::index_view<Expression<Args...>, C> constructor)
{
    using Tag = boost::mp11::mp_back<boost::mp11::mp_list<Args...>>;
    if constexpr (is_atomic_state_tag_v<Tag>)
        return std::same_as<TagFactKind<Tag>, tyr::formalism::StaticTag>;
    else if constexpr (is_atomic_goal_tag_v<Tag> || std::same_as<Tag, BotTag> || std::same_as<Tag, TopTag> || std::same_as<Tag, UniversalTag>
                       || std::same_as<Tag, OneOfTag> || std::same_as<Tag, NominalTag>)
        return true;
    else if constexpr (requires { constructor.input(); })
        return false;
    else if constexpr (requires { constructor.edges(); })
    {
        const auto is_static = [](auto argument) { return std::visit([](auto child) { return child.is_static(); }, argument); };
        return is_static(constructor.sources()) && is_static(constructor.edges()) && is_static(constructor.targets());
    }
    else if constexpr (requires {
                           constructor.left_operand();
                           constructor.right_operand();
                       })
    {
        // An operand is a view, or a variant of views (comparisons of scalars).
        const auto is_static = [](auto argument)
        {
            if constexpr (requires { argument.is_static(); })
                return argument.is_static();
            else
                return std::visit([](auto child) { return child.is_static(); }, argument);
        };
        return is_static(constructor.left_operand()) && is_static(constructor.right_operand());
    }
    else if constexpr (requires {
                           constructor.left_operand();
                           constructor.right_operand();
                       })
        return constructor.left_operand().is_static() && constructor.right_operand().is_static();
    else if constexpr (requires { constructor.args(); })
        return std::ranges::all_of(constructor.args(), [](auto child) { return child.is_static(); });
    else if constexpr (requires { constructor.operand(); })
        return constructor.operand().is_static();
    else if constexpr (requires {
                           constructor.role();
                           constructor.qualifier();
                       })
        return constructor.role().is_static() && constructor.qualifier().is_static();
    else if constexpr (requires { constructor.role(); })
        return constructor.role().is_static();
    else
        static_assert(false, "unhandled DL constructor staticness");
}

/// Records without derived metadata are inserted as they are.
template<typename T, typename Repository>
void prepare(urd::data<T>&, const Repository&)
{
}

template<CategoryTag Category, typename Repository>
void prepare(urd::data<Constructor<Category>>& data, const Repository& repository)
{
    data.is_static = std::visit([&](auto index) { return infer_is_static(repository.view(index)); }, data.variant);
}

}  // namespace runir::kr::description_logic::detail

#endif
