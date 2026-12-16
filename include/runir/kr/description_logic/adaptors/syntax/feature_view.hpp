// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_data.hpp"

#include <concepts>
#include <cstddef>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace runir::kr::description_logic::adaptors
{
/// The syntactic complexity of a concrete (DL) feature, its DL feature's (defined in syntactic_complexity.hpp),
/// declared before its view, whose functions() list it.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<FeatureTag>, C>& view);
}  // namespace runir::kr::description_logic::adaptors

namespace urd
{
template<runir::kr::features::FeatureTag FeatureTag, typename V>
struct view_mixin<runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto feature() const noexcept { return self().template member<&urd::record_of<V>::feature>(); }


    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::adaptors::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

namespace runir::kr::description_logic::adaptors
{
/// The arity of a DL relation feature: a concept's 1, a role's 2.
template<typename C>
std::size_t arity(const urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C>& view)
{
    return std::visit(
        []<typename Expression>(Expression expression) -> std::size_t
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
        view.feature());
}
}  // namespace runir::kr::description_logic::adaptors

#endif
