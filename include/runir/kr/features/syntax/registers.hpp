// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_REGISTERS_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_REGISTERS_HPP_

#include "runir/kr/description_logic/adaptors/syntax/inputs.hpp"
#include "runir/kr/datalog/adaptors/syntax/program_view.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/propositional/adaptors/syntax/feature_view.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"
#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <variant>

namespace runir::kr::features
{

template<runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::description_logic::CategoryTag Category>
bool reads_register(urd::index_view<Feature<FeatureTag>, C> feature, runir::kr::description_logic::RegisterIdentifier<Category> reg);

template<runir::kr::features::FeatureTag FeatureTag, typename C>
bool reads_indexical(urd::index_view<Feature<FeatureTag>, C> feature);

}  // namespace runir::kr::features

namespace runir::kr::indexicals::adaptors
{

/// Whether an indexical feature is the register `reg`.
template<runir::kr::features::FeatureTag FeatureCategory, typename C, runir::kr::description_logic::CategoryTag Category>
bool reads_register(urd::index_view<ConcreteFeature<FeatureCategory>, C> feature, runir::kr::description_logic::RegisterIdentifier<Category> reg)
{
    return std::visit(
        [&](auto reference)
        {
            using Reference = typename decltype(reference)::value_type;
            if constexpr (is_register<Reference> && std::same_as<Reference, Register<Category>>)
                return reference.identifier() == reg;
            else
                return false;
        },
        feature.reference());
}


}  // namespace runir::kr::indexicals::adaptors


namespace runir::kr::features
{

/// Whether a feature reads the register `reg`: an indexical feature is it, any other reads it where a feature bound
/// to its inputs does.
template<runir::kr::features::FeatureTag FeatureTag, typename C, runir::kr::description_logic::CategoryTag Category>
bool reads_register(urd::index_view<Feature<FeatureTag>, C> feature, runir::kr::description_logic::RegisterIdentifier<Category> reg)
{
    return std::visit(
        [&]<typename Concrete>(Concrete concrete)
        {
            if constexpr (language_position<typename Concrete::value_type> == boost::mp11::mp_find<FeatureLanguages, IndexicalTag>::value)
                return runir::kr::indexicals::adaptors::reads_register(concrete, reg);
            else
            {
                auto result = false;
                for_each_bound_feature(concrete, [&](auto bound) { result = result || runir::kr::features::reads_register(bound, reg); });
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
                for_each_bound_feature(concrete, [&](auto bound) { result = result || runir::kr::features::reads_indexical(bound); });
                return result;
            }
        },
        feature.variant());
}

}  // namespace runir::kr::features

#endif
