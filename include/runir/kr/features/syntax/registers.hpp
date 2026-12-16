// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_REGISTERS_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_REGISTERS_HPP_

#include "runir/kr/features/languages_syntax.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <variant>

namespace runir::kr::features
{

template<runir::kr::features::FeatureTag FeatureTag, typename C>
bool reads_register(urd::index_view<Feature<FeatureTag>, C> feature, runir::kr::features::RegisterIdentifier reg);

template<runir::kr::features::FeatureTag FeatureTag, typename C>
bool reads_indexical(urd::index_view<Feature<FeatureTag>, C> feature);

}  // namespace runir::kr::features

namespace runir::kr::indexicals::outputs
{

/// Whether an indexical feature is the register `reg`.
template<runir::kr::features::FeatureTag FeatureCategory, typename C>
bool reads_register(urd::index_view<ConcreteFeature<FeatureCategory>, C> feature, runir::kr::features::RegisterIdentifier reg)
{
    return std::visit(
        [&](auto reference)
        {
            using Reference = typename decltype(reference)::value_type;
            if constexpr (std::same_as<Reference, Register>)
                return reference.identifier() == reg;
            else
                return false;
        },
        feature.reference());
}


}  // namespace runir::kr::indexicals::outputs


namespace runir::kr::features
{

/// Whether a feature reads the register `reg`: an indexical feature is it, any other reads it where a feature bound
/// to its inputs does.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
bool reads_register(urd::index_view<Feature<FeatureTag>, C> feature, runir::kr::features::RegisterIdentifier reg)
{
    return std::visit(
        [&]<typename Concrete>(Concrete concrete)
        {
            if constexpr (language_position<typename Concrete::value_type> == boost::mp11::mp_find<FeatureLanguages, IndexicalTag>::value)
                return runir::kr::indexicals::outputs::reads_register(concrete, reg);
            else
            {
                auto result = false;
                for_each_input(concrete, [&](auto input) { result = result || runir::kr::features::reads_register(input.feature(), reg); });
                return result;
            }
        },
        feature.variant());
}

/// Whether a feature reads an indexical (a register or an argument): it is one, or a feature bound to its inputs reads
/// one. Such a feature's value depends on the activation it is evaluated in.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
bool reads_indexical(urd::index_view<Feature<FeatureTag>, C> feature)
{
    return std::visit(
        []<typename Concrete>(Concrete concrete)
        {
            if constexpr (language_position<typename Concrete::value_type> == boost::mp11::mp_find<FeatureLanguages, IndexicalTag>::value)
                return true;
            else
            {
                auto result = false;
                for_each_input(concrete, [&](auto input) { result = result || runir::kr::features::reads_indexical(input.feature()); });
                return result;
            }
        },
        feature.variant());
}

}  // namespace runir::kr::features

#endif
