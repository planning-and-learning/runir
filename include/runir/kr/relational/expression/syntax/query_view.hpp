// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_VIEW_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_VIEW_HPP_

#include "runir/kr/relational/expression/syntax/query_data.hpp"
#include "runir/kr/relational/inputs/syntax/input_view.hpp"

#include <concepts>
#include <cstddef>
#include <fmt/base.h>
#include <ranges>
#include <type_traits>
#include <tyr/formalism/object_view.hpp>
#include <tyr/formalism/predicate_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::relational::expression
{
/// The syntactic complexity of a query and of a query projection (defined in syntactic_complexity.hpp), declared
/// before their views, whose functions() list it.
template<typename Tag, typename C>
std::size_t syntactic_complexity(const urd::index_view<runir::kr::relational::expression::Query<Tag>, C>& view);

std::size_t syntactic_complexity(const QueryView<>& view);
}  // namespace runir::kr::relational::expression

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::relational::expression::QueryColumn, V>
{
    const auto& name() const noexcept { return member<&record_of<V>::name>(*this); }
};

template<typename Tag, typename V>
struct view_mixin<runir::kr::relational::expression::Query<Tag>, V>
{
    auto variant() const noexcept
        requires std::same_as<Tag, void>
    { return member<&record_of<V>::variant>(*this); }

    [[nodiscard]] bool is_static() const noexcept
        requires std::same_as<Tag, void>
    { return member<&record_of<V>::is_static>(*this); }

    auto operand() const noexcept
        requires(std::same_as<Tag, runir::kr::relational::expression::QueryProjectTag> || std::same_as<Tag, runir::kr::relational::expression::QueryRenameTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QuerySelectEqualTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QuerySelectValueTag>)
    { return member<&record_of<V>::operand>(*this); }

    /// The input a leaf reads.
    auto input() const noexcept
        requires runir::kr::relational::expression::QueryInputTag<Tag>
    { return member<&record_of<V>::input>(*this); }

    auto left_operand() const noexcept
        requires(std::same_as<Tag, runir::kr::relational::expression::QueryJoinTag> || std::same_as<Tag, runir::kr::relational::expression::QueryUnionTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryDifferenceTag>)
    { return member<&record_of<V>::left_operand>(*this); }

    auto right_operand() const noexcept
        requires(std::same_as<Tag, runir::kr::relational::expression::QueryJoinTag> || std::same_as<Tag, runir::kr::relational::expression::QueryUnionTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryDifferenceTag>)
    { return member<&record_of<V>::right_operand>(*this); }

    auto left_column() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QuerySelectEqualTag>
    { return member<&record_of<V>::left_column>(*this); }

    auto right_column() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QuerySelectEqualTag>
    { return member<&record_of<V>::right_column>(*this); }

    auto column() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QuerySelectValueTag>
    { return member<&record_of<V>::column>(*this); }

    auto object() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QuerySelectValueTag>
    { return member<&record_of<V>::object>(*this); }

    auto args() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QueryGenericJoinTag>
    { return member<&record_of<V>::args>(*this); }

    auto variable_order() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QueryGenericJoinTag>
    { return member<&record_of<V>::variable_order>(*this); }

    auto output_order() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QueryGenericJoinTag>
    { return member<&record_of<V>::output_order>(*this); }

    auto columns() const noexcept
        requires(!std::same_as<Tag, void>)
    { return member<&record_of<V>::columns>(*this); }

    /// Its plan, derived when it was interned.
    const auto& plan() const noexcept
        requires(std::same_as<Tag, runir::kr::relational::expression::QueryJoinTag> || std::same_as<Tag, runir::kr::relational::expression::QueryUnionTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryDifferenceTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryProjectTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QuerySelectEqualTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QuerySelectValueTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryGenericJoinTag>)
    { return member<&record_of<V>::plan>(*this); }

    [[nodiscard]] std::span<const ygg::ColumnLayout> schema() const noexcept
        requires(!std::same_as<Tag, void>)
    {
        if constexpr (requires { member<&record_of<V>::plan>(*this).output_columns; })
            return member<&record_of<V>::plan>(*this).output_columns;
        else
            return { member<&record_of<V>::schema>(*this).data(), member<&record_of<V>::schema>(*this).size() };
    }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::relational::expression::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

namespace runir::kr::relational::expression
{
/// The columns of a query, read through its variant for a query of any operation (its operation's).
template<typename Tag>
auto columns_of(QueryView<Tag> view)
{
    if constexpr (std::same_as<Tag, void>)
        return std::visit([](auto concrete) { return concrete.columns(); }, view.variant());
    else
        return view.columns();
}

/// The schema of a query, read through its variant for a query of any operation (its operation's).
template<typename Tag>
std::span<const ygg::ColumnLayout> schema_of(QueryView<Tag> view)
{
    if constexpr (std::same_as<Tag, void>)
        return std::visit([](auto concrete) { return concrete.schema(); }, view.variant());
    else
        return view.schema();
}
}  // namespace runir::kr::relational::expression

/// A query column: its name. Defined in src/kr/relational/expression/syntax/formatter.cpp.
template<>
struct fmt::formatter<runir::kr::relational::expression::QueryColumnView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::relational::expression::QueryColumnView& value, fmt::format_context& context) const;
};

/// A query: (keyword components...); a query of any kind (Query<>) as the query it holds.
template<typename Tag>
struct fmt::formatter<runir::kr::relational::expression::QueryView<Tag>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::relational::expression::QueryView<Tag>& value, fmt::format_context& context) const;
};

#endif
