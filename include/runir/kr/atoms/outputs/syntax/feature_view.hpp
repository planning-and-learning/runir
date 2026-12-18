// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_ATOMS_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/atoms/outputs/syntax/feature_data.hpp"
#include "runir/kr/atoms/syntax/atom_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <cstddef>
#include <fmt/base.h>
#include <urd/elements/view.hpp>
#include <variant>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::atoms::outputs
{

/// The syntactic complexity of an atoms feature: 1, a leaf.
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& /*view*/)
{ return 1; }

}  // namespace runir::kr::atoms::outputs

namespace urd
{

template<runir::kr::atoms::outputs::OutputCategory Category, typename V>
struct view_mixin<runir::kr::atoms::outputs::ConcreteFeature<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// The atoms it is (in the atoms repository).
    auto expression() const noexcept { return self().template member<&urd::record_of<V>::expression>(); }

    static constexpr auto functions() noexcept
    {
        if constexpr (urd::Indexed<V>)
            return urd::Functions<
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::atoms::outputs::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::atoms::outputs
{

/// An atoms feature reads no inputs: it reads the state and the goal.
template<OutputCategory Category, typename C, typename Visit>
void for_each_input(urd::index_view<ConcreteFeature<Category>, C> /*feature*/, Visit&& /*visit*/) noexcept
{
}

/// Whether an atoms feature is static: its atoms' (stored on them).
template<OutputCategory Category, typename C>
bool is_static(urd::index_view<ConcreteFeature<Category>, C> feature)
{ return std::visit([](auto atom) { return atom.is_static(); }, feature.expression()); }

/// The arity of an atoms feature: its predicate's.
template<typename C>
std::size_t arity(const urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C>& view)
{ return std::visit([](auto atom) { return static_cast<std::size_t>(atom.predicate().arity()); }, view.expression()); }

}  // namespace runir::kr::atoms::outputs

/// An atoms feature: its atoms, (q_atomic_state "p") or (q_atomic_goal "p" true). Defined in
/// src/kr/atoms/syntax/formatter.cpp.
template<runir::kr::atoms::outputs::OutputCategory Category>
struct fmt::formatter<urd::index_view<runir::kr::atoms::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::atoms::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value,
                                         fmt::format_context& context) const;
};

#endif
