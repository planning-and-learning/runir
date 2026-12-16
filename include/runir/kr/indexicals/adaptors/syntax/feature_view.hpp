// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_INDEXICALS_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/indexicals/syntax/argument_view.hpp"
#include "runir/kr/indexicals/adaptors/syntax/feature_data.hpp"
#include "runir/kr/indexicals/syntax/register_view.hpp"

#include <cstddef>
#include <variant>
#include <urd/elements/view.hpp>

namespace runir::kr::indexicals::adaptors
{

/// The syntactic complexity of an indexical feature: 1, a leaf.
template<runir::kr::features::FeatureTag Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& /*view*/)
{ return 1; }

}  // namespace runir::kr::indexicals::adaptors

namespace urd
{

template<runir::kr::features::FeatureTag Category, typename V>
struct view_mixin<runir::kr::indexicals::adaptors::ConcreteFeature<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// The register or argument it refers to: a variant of their views.
    auto reference() const noexcept { return self().template member<&urd::record_of<V>::reference>(); }

    static constexpr auto functions() noexcept
    {
        if constexpr (urd::Indexed<V>)
            return urd::Functions<
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::indexicals::adaptors::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::indexicals::adaptors
{

/// An indexical feature is bound to no feature: it reads the execution state.
template<runir::kr::features::FeatureTag Category, typename C, typename Visit>
void for_each_bound_feature(urd::index_view<ConcreteFeature<Category>, C> /*feature*/, Visit&& /*visit*/) noexcept
{
}

/// The arity of an indexical relation feature: its register's or argument's (a concept's 1, a role's 2).
template<typename C>
std::size_t arity(const urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C>& view)
{
    return std::visit(
        []<typename Reference>(Reference) -> std::size_t
        { return std::same_as<category_of_t<urd::view_kind_t<Reference>>, runir::kr::description_logic::ConceptTag> ? 1 : 2; },
        view.reference());
}

}  // namespace runir::kr::indexicals::adaptors

#endif
