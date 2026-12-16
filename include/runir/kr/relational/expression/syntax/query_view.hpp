// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_VIEW_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_QUERY_VIEW_HPP_

#include "runir/kr/relational/inputs/syntax/input_view.hpp"
#include "runir/kr/relational/expression/syntax/query_data.hpp"

#include <concepts>
#include <cstddef>
#include <ranges>
#include <type_traits>
#include <tyr/formalism/object_view.hpp>
#include <tyr/formalism/predicate_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <fmt/base.h>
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
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& name() const noexcept { return self().template member<&urd::record_of<V>::name>(); }
};

template<typename Tag, typename V>
struct view_mixin<runir::kr::relational::expression::Query<Tag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto variant() const noexcept
        requires std::same_as<Tag, void>
    { return self().template member<&urd::record_of<V>::variant>(); }

    [[nodiscard]] bool is_static() const noexcept
        requires std::same_as<Tag, void>
    { return self().template member<&urd::record_of<V>::is_static>(); }

    auto predicate() const noexcept
        requires(runir::kr::relational::expression::is_atomic_state_tag_v<Tag> || runir::kr::relational::expression::is_atomic_goal_tag_v<Tag>)
    { return self().template member<&urd::record_of<V>::predicate>(); }

    auto polarity() const noexcept
        requires runir::kr::relational::expression::is_atomic_goal_tag_v<Tag>
    { return self().template member<&urd::record_of<V>::polarity>(); }

    auto operand() const noexcept
        requires(std::same_as<Tag, runir::kr::relational::expression::QueryProjectTag> || std::same_as<Tag, runir::kr::relational::expression::QueryRenameTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QuerySelectEqualTag> || std::same_as<Tag, runir::kr::relational::expression::QuerySelectValueTag>)
    { return self().template member<&urd::record_of<V>::operand>(); }

    /// The input a leaf reads.
    auto input() const noexcept
        requires runir::kr::relational::expression::QueryInputTag<Tag>
    { return self().template member<&urd::record_of<V>::input>(); }

    auto left_operand() const noexcept
        requires(std::same_as<Tag, runir::kr::relational::expression::QueryJoinTag> || std::same_as<Tag, runir::kr::relational::expression::QueryUnionTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryDifferenceTag>)
    { return self().template member<&urd::record_of<V>::left_operand>(); }

    auto right_operand() const noexcept
        requires(std::same_as<Tag, runir::kr::relational::expression::QueryJoinTag> || std::same_as<Tag, runir::kr::relational::expression::QueryUnionTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryDifferenceTag>)
    { return self().template member<&urd::record_of<V>::right_operand>(); }

    auto left_column() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QuerySelectEqualTag>
    { return self().template member<&urd::record_of<V>::left_column>(); }

    auto right_column() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QuerySelectEqualTag>
    { return self().template member<&urd::record_of<V>::right_column>(); }

    auto column() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QuerySelectValueTag>
    { return self().template member<&urd::record_of<V>::column>(); }

    auto object() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QuerySelectValueTag>
    { return self().template member<&urd::record_of<V>::object>(); }

    auto args() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QueryGenericJoinTag>
    { return self().template member<&urd::record_of<V>::args>(); }

    auto variable_order() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QueryGenericJoinTag>
    { return self().template member<&urd::record_of<V>::variable_order>(); }

    auto output_order() const noexcept
        requires std::same_as<Tag, runir::kr::relational::expression::QueryGenericJoinTag>
    { return self().template member<&urd::record_of<V>::output_order>(); }

    auto columns() const noexcept
        requires(!std::same_as<Tag, void>)
    { return self().template member<&urd::record_of<V>::columns>(); }

    /// Its plan, derived when it was interned.
    const auto& plan() const noexcept
        requires(std::same_as<Tag, runir::kr::relational::expression::QueryJoinTag> || std::same_as<Tag, runir::kr::relational::expression::QueryUnionTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryDifferenceTag> || std::same_as<Tag, runir::kr::relational::expression::QueryProjectTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QuerySelectEqualTag> || std::same_as<Tag, runir::kr::relational::expression::QuerySelectValueTag>
                 || std::same_as<Tag, runir::kr::relational::expression::QueryGenericJoinTag>)
    { return self().template member<&urd::record_of<V>::plan>(); }

    [[nodiscard]] std::span<const ygg::ColumnLayout> schema() const noexcept
        requires(!std::same_as<Tag, void>)
    {
        if constexpr (requires { self().template member<&urd::record_of<V>::plan>().output_columns; })
            return self().template member<&urd::record_of<V>::plan>().output_columns;
        else
            return { self().template member<&urd::record_of<V>::schema>().data(), self().template member<&urd::record_of<V>::schema>().size() };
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
struct fmt::formatter<urd::index_view<runir::kr::relational::expression::QueryColumn, runir::kr::relational::expression::Repository>> :
    ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::relational::expression::QueryColumn, runir::kr::relational::expression::Repository>& value,
                                         fmt::format_context& context) const;
};

/// A query: (keyword components...); a query of any kind (Query<>) as the query it holds.
template<typename Tag>
struct fmt::formatter<urd::index_view<runir::kr::relational::expression::Query<Tag>, runir::kr::relational::expression::Repository>> :
    ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::relational::expression::Query<Tag>, runir::kr::relational::expression::Repository>& value,
                                         fmt::format_context& context) const;
};


#endif
