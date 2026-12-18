// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/description_logic/inputs/syntax/inputs.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/syntactic_complexity.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_data.hpp"

#include <concepts>
#include <cstddef>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::description_logic::outputs
{
/// The syntactic complexity of a concrete (DL) feature: its expression's.
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view)
{ return std::visit([](auto expression) { return runir::kr::description_logic::semantics::syntactic_complexity(expression); }, view.expression()); }
}  // namespace runir::kr::description_logic::outputs

namespace urd
{
template<runir::kr::features::FeatureTag Category, typename V>
struct view_mixin<runir::kr::description_logic::outputs::ConcreteFeature<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto expression() const noexcept { return self().template member<&urd::record_of<V>::expression>(); }


    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::outputs::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

namespace runir::kr::description_logic::outputs
{
/// The arity of a DL relation feature: a concept's 1, a role's 2.
template<typename C>
std::size_t arity(const urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C>& view)
{
    return std::visit(
        []<typename Expression>(Expression) -> std::size_t
        {
            using Kind = urd::view_kind_t<Expression>;
            if constexpr (std::same_as<Kind, Constructor<ConceptTag>>)
                return 1;
            else
            {
                static_assert(std::same_as<Kind, Constructor<RoleTag>>);
                return 2;
            }
        },
        view.expression());
}

/// Visits the inputs a concrete (DL) feature reads: its expression's.
template<OutputCategory Category, typename C, typename Visit>
void for_each_input(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{ runir::kr::description_logic::inputs::for_each_input(feature.expression(), visit); }

/// Whether a DL feature is static: its concept's or role's (stored on the constructor, its inputs as their bound features).
template<OutputCategory Category, typename C>
bool is_static(urd::index_view<ConcreteFeature<Category>, C> feature)
{ return std::visit([](auto expression) { return expression.is_static(); }, feature.expression()); }
}  // namespace runir::kr::description_logic::outputs

/// A DL feature: its concept or role. Defined in src/kr/description_logic/syntax/formatter.cpp.
template<runir::kr::description_logic::outputs::OutputCategory Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value, fmt::format_context& context) const;
};

#endif
