// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/syntax/formatter.hpp"

#include "runir/kr/dl/declarations_instantiations.hpp"
#include "runir/kr/dl/semantics/formatter.hpp"
#include "runir/kr/features/dl/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <algorithm>
#include <fmt/format.h>
#include <optional>
#include <string>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <variant>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace
{
/// The head of a q_head with `arity` columns; none for any other query.
template<typename C>
std::optional<std::string> query_head(urd::index_view<runir::kr::dl::Query<runir::kr::dl::QueryHeadTag>, C> view, size_t arity)
{
    if (view.columns().size() != arity)
        return std::nullopt;
    return std::string(view.relation().name());
}

template<typename V>
std::optional<std::string> query_head(V, size_t)
{ return std::nullopt; }

template<typename C>
std::optional<std::string> query_head(urd::index_view<runir::kr::dl::Query<>, C> view, size_t arity)
{
    return std::visit([&](auto concrete) { return query_head(concrete, arity); }, view.variant());
}

/// The head that a feature's expression reads whole, as `(:head h)` parses into (parse_head_feature in
/// src/kr/policy/syntax/parser.cpp): a projection of a q_head onto its columns in their order, b_nonempty of a q_head
/// without columns, or n_value of one with one column.
template<runir::kr::dl::ConceptOrRoleTag Category, typename C>
std::optional<std::string> read_head(urd::index_view<runir::kr::dl::QueryProjection<Category>, C> view)
{
    const auto columns = view.columns();
    const auto arity = std::same_as<Category, runir::kr::dl::ConceptTag> ? size_t { 1 } : size_t { 2 };
    auto result = query_head(view.operand(), arity);
    if (result)
        std::visit(
            [&](auto concrete)
            {
                if constexpr (requires { concrete.relation(); })
                    if (!std::ranges::equal(concrete.columns(), columns))
                        result.reset();
            },
            view.operand().variant());
    return result;
}

template<typename C>
std::optional<std::string> read_head(urd::index_view<runir::kr::dl::Boolean<runir::kr::dl::SemanticFamily, runir::kr::dl::NonemptyTag>, C> view)
{
    return std::visit([&](auto operand) { return query_head(operand, 0); }, view.operand());
}

template<typename C>
std::optional<std::string> read_head(urd::index_view<runir::kr::dl::Numerical<runir::kr::dl::SemanticFamily, runir::kr::dl::ValueTag>, C> view)
{ return query_head(view.operand(), 1); }

template<typename V>
std::optional<std::string> read_head(V)
{ return std::nullopt; }
}  // namespace

template<runir::kr::features::FeatureTag FeatureTag, typename C>
fmt::format_context::iterator
fmt::formatter<urd::index_view<runir::kr::features::Feature<FeatureTag>, C>>::format(const urd::index_view<runir::kr::features::Feature<FeatureTag>, C>& value,
                                                                            fmt::format_context& context) const
{
    return std::visit([&](auto concrete) { return fmt::format_to(context.out(), "{}", concrete); }, value.variant());
}

template<runir::kr::features::FeatureTag FeatureTag, typename C>
fmt::format_context::iterator
fmt::formatter<urd::index_view<runir::kr::features::dl::ConcreteFeature<FeatureTag>, C>>::format(const urd::index_view<runir::kr::features::dl::ConcreteFeature<FeatureTag>, C>& value,
                                                                                    fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "(:{}", FeatureTag::keyword);
    {
        const auto deeper = urd::scoped_indent();
        out = fmt::format_to(out, "{}(:symbol {})", urd::new_line(), value.symbol());
        // A feature that reads a :datalog head whole prints as it is written, so that the program parses again.
        auto head = std::optional<std::string>();
        if constexpr (requires { value.feature().variant(); })
            head = std::visit([](auto concrete) { return read_head(concrete); }, value.feature().variant());
        if (head)
            out = fmt::format_to(out, "{}(:head {})", urd::new_line(), *head);
        else
            out = fmt::format_to(out, "{}(:expression {})", urd::new_line(), value.feature());
    }
    return fmt::format_to(out, "{})", urd::new_line());
}

// The features over the policy repository.
template struct fmt::formatter<urd::index_view<runir::kr::features::Feature<runir::kr::dl::ConceptTag>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::Feature<runir::kr::dl::RoleTag>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::Feature<runir::kr::dl::BooleanTag>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::Feature<runir::kr::dl::NumericalTag>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::Feature<runir::kr::features::QueryFeature>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::dl::ConcreteFeature<runir::kr::dl::ConceptTag>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::dl::ConcreteFeature<runir::kr::dl::RoleTag>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::dl::ConcreteFeature<runir::kr::dl::BooleanTag>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::dl::ConcreteFeature<runir::kr::dl::NumericalTag>, runir::kr::policy::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::dl::ConcreteFeature<runir::kr::features::QueryFeature>, runir::kr::policy::Repository>>;
