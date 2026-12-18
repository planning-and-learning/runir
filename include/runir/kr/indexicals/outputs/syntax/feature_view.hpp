// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_INDEXICALS_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/indexicals/syntax/argument_view.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_data.hpp"
#include "runir/kr/indexicals/syntax/register_view.hpp"

#include <cstddef>
#include <variant>
#include <urd/elements/view.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::indexicals::outputs
{

/// The syntactic complexity of an indexical feature: 1, a leaf.
template<runir::kr::features::FeatureTag Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& /*view*/)
{ return 1; }

}  // namespace runir::kr::indexicals::outputs

namespace urd
{

template<runir::kr::features::FeatureTag Category, typename V>
struct view_mixin<runir::kr::indexicals::outputs::ConcreteFeature<Category>, V>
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
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::indexicals::outputs::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::indexicals::outputs
{

/// An indexical feature reads no inputs: it reads the execution state.
template<runir::kr::features::FeatureTag Category, typename C, typename Visit>
void for_each_input(urd::index_view<ConcreteFeature<Category>, C> /*feature*/, Visit&& /*visit*/) noexcept
{
}

/// An indexical feature reads the scope, which changes with every call: never static.
template<runir::kr::features::FeatureTag Category, typename C>
bool is_static(urd::index_view<ConcreteFeature<Category>, C> /*feature*/) noexcept
{ return false; }

/// The arity of an indexical relation feature: its register's or argument's, as declared.
template<typename C>
std::size_t arity(const urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C>& view)
{ return std::visit([](auto reference) { return std::size_t(reference.arity()); }, view.reference()); }

}  // namespace runir::kr::indexicals::outputs

/// An indexical feature: (:register r), (:argument x). Defined in src/kr/indexicals/syntax/formatter.cpp.
template<runir::kr::indexicals::outputs::OutputCategory Category>
struct fmt::formatter<urd::index_view<runir::kr::indexicals::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::indexicals::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value, fmt::format_context& context) const;
};

#endif
