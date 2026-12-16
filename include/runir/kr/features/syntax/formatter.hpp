// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"

#include <string_view>
#include <fmt/format.h>
#include <urd/elements/flat_containers.hpp>

// The features, as the parser reads them: each formatter's format is defined in src/kr/features/syntax/formatter.cpp and
// explicitly instantiated there for the policy repository.

/// A feature: as its concrete feature.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::features::Feature<FeatureTag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::features::Feature<FeatureTag>, C>& value, fmt::format_context& context) const;
};

/// A feature over a DL expression, one section per line: (:boolean (:symbol s) (:expression e)).
template<runir::kr::features::FeatureTag FeatureTag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>, C>& value,
                                         fmt::format_context& context) const;
};

/// An indexical feature: its expression, (:expression (c_register r)).
template<runir::kr::features::FeatureTag Category, typename C>
struct fmt::formatter<urd::index_view<runir::kr::indexicals::adaptors::ConcreteFeature<Category>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::indexicals::adaptors::ConcreteFeature<Category>, C>& value,
                                         fmt::format_context& context) const;
};

/// A Datalog feature: the head it reads, (:head h).
template<runir::kr::features::FeatureTag Category, typename C>
struct fmt::formatter<urd::index_view<runir::kr::datalog::adaptors::ConcreteFeature<Category>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::datalog::adaptors::ConcreteFeature<Category>, C>& value,
                                         fmt::format_context& context) const;
};

/// A measure feature: its expression, (:expression (n_count e)).
template<runir::kr::measures::adaptors::MeasureCategory Category, typename C>
struct fmt::formatter<urd::index_view<runir::kr::measures::adaptors::ConcreteFeature<Category>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::measures::adaptors::ConcreteFeature<Category>, C>& value,
                                         fmt::format_context& context) const;
};

/// An arithmetic feature: its expression, (:expression (n_add A B)).
template<runir::kr::arithmetic::adaptors::ArithmeticCategory Category, typename C>
struct fmt::formatter<urd::index_view<runir::kr::arithmetic::adaptors::ConcreteFeature<Category>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::arithmetic::adaptors::ConcreteFeature<Category>, C>& value,
                                         fmt::format_context& context) const;
};

/// A propositional feature: its expression, (:expression (b_and A B)).
template<runir::kr::propositional::adaptors::PropositionalCategory Category, typename C>
struct fmt::formatter<urd::index_view<runir::kr::propositional::adaptors::ConcreteFeature<Category>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::propositional::adaptors::ConcreteFeature<Category>, C>& value,
                                         fmt::format_context& context) const;
};

/// A relational feature: its query, (:expression Q).
template<runir::kr::relational::adaptors::QueryCategory Category, typename C>
struct fmt::formatter<urd::index_view<runir::kr::relational::adaptors::ConcreteFeature<Category>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::relational::adaptors::ConcreteFeature<Category>, C>& value,
                                         fmt::format_context& context) const;
};

/// A register: its name.
template<runir::kr::description_logic::ConceptOrRoleTag Category, typename C>
struct fmt::formatter<urd::index_view<runir::kr::indexicals::Register<Category>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::indexicals::Register<Category>, C>& value,
                                         fmt::format_context& context) const
    { return fmt::format_to(context.out(), "{}", std::string_view(value.name())); }
};

/// A call argument: its name.
template<runir::kr::description_logic::ValueCategoryTag Category, typename C>
struct fmt::formatter<urd::index_view<runir::kr::indexicals::Argument<Category>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::indexicals::Argument<Category>, C>& value,
                                         fmt::format_context& context) const
    { return fmt::format_to(context.out(), "{}", std::string_view(value.name())); }
};

#endif
