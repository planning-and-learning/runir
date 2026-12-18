// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_MEASURES_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/measures/outputs/syntax/feature_data.hpp"
#include "runir/kr/measures/syntax/measure_view.hpp"

#include <cstddef>
#include <urd/elements/view.hpp>
#include <fmt/base.h>
#include <variant>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::measures::outputs
{
/// The relation feature a measure feature measures and its syntactic complexity (defined below), declared before its
/// view, whose functions() list them.
template<OutputCategory Category, typename C>
urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository> operand(const urd::index_view<ConcreteFeature<Category>, C>& feature);

template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view);
}  // namespace runir::kr::measures::outputs

namespace urd
{

template<runir::kr::measures::outputs::OutputCategory Category, typename V>
struct view_mixin<runir::kr::measures::outputs::ConcreteFeature<Category>, V>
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
                                  &runir::kr::measures::outputs::operand)>,
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::measures::outputs::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::measures::outputs
{

/// The relation feature a measure feature measures: its measure's operand.
template<OutputCategory Category, typename C>
urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository> operand(const urd::index_view<ConcreteFeature<Category>, C>& feature)
{ return std::visit([](auto measure) { return measure.operand().feature(); }, feature.expression()); }

/// The syntactic complexity of a measure feature: 1 plus its operand's (features::syntactic_complexity, found when
/// instantiated).
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view)
{ return 1 + syntactic_complexity(operand(view)); }

/// Calls visit(input) with the input its measure reads.
template<OutputCategory Category, typename C, typename Visit>
void for_each_input(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{ std::visit([&](auto measure) { visit(measure.operand()); }, feature.expression()); }

/// Whether a measure feature is static: its measure's (stored on it).
template<OutputCategory Category, typename C>
bool is_static(urd::index_view<ConcreteFeature<Category>, C> feature)
{ return std::visit([](auto measure) { return measure.is_static(); }, feature.expression()); }

}  // namespace runir::kr::measures::outputs

/// A measure feature: (b_nonempty R), (n_count R), (n_min x R). Defined in src/kr/measures/syntax/formatter.cpp.
template<runir::kr::measures::outputs::OutputCategory Category>
struct fmt::formatter<urd::index_view<runir::kr::measures::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::measures::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value, fmt::format_context& context) const;
};

#endif
