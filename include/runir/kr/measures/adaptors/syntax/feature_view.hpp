// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_MEASURES_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/measures/adaptors/syntax/feature_data.hpp"
#include "runir/kr/measures/syntax/measure_view.hpp"

#include <cstddef>
#include <urd/elements/view.hpp>

namespace runir::kr::measures::adaptors
{
/// The relation feature a measure feature measures and its syntactic complexity (defined below), declared before its
/// view, whose functions() list them.
template<MeasureCategory Category, typename C>
urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository> operand(const urd::index_view<ConcreteFeature<Category>, C>& feature);

template<MeasureCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view);
}  // namespace runir::kr::measures::adaptors

namespace urd
{

template<runir::kr::measures::adaptors::MeasureCategory Category, typename V>
struct view_mixin<runir::kr::measures::adaptors::ConcreteFeature<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// The measure it is (in the measures repository).
    auto expression() const noexcept { return self().template member<&urd::record_of<V>::expression>(); }

    static constexpr auto functions() noexcept
    {
        // operand() and syntactic_complexity() where they are defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<
                urd::function<"operand",
                              static_cast<urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository> (*)(const V&)>(
                                  &runir::kr::measures::adaptors::operand)>,
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::measures::adaptors::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::measures::adaptors
{

/// The relation feature a measure feature measures: its measure's operand.
template<MeasureCategory Category, typename C>
urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository> operand(const urd::index_view<ConcreteFeature<Category>, C>& feature)
{ return feature.expression().operand(); }

/// The syntactic complexity of a measure feature: 1 plus its operand's (features::syntactic_complexity, found when
/// instantiated).
template<MeasureCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view)
{ return 1 + syntactic_complexity(operand(view)); }

/// Calls visit(feature) with its operand.
template<MeasureCategory Category, typename C, typename Visit>
void for_each_bound_feature(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{ visit(operand(feature)); }

}  // namespace runir::kr::measures::adaptors

#endif
