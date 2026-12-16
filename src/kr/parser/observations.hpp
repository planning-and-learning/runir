// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PARSER_OBSERVATIONS_HPP_
#define RUNIR_KR_PARSER_OBSERVATIONS_HPP_

#include <yggdrasil/diagnostics/x3.hpp>
#include "runir/kr/policy/syntax/ast/ast.hpp"
#include "runir/kr/policy/syntax/condition_data.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/syntax/effect_data.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"

#include <boost/variant/apply_visitor.hpp>
#include <concepts>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <urd/elements/children.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/maps/std_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/formalism/builder.hpp>

namespace runir::kr::parser::observations
{

template<typename FeatureTag>
auto require_feature(const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<FeatureTag>>>, urd::stable_refs>& features,
                     const runir::kr::description_logic::grammar::ast::Identifier& name,
                     const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto it = features.find(name.text);
    if (it == features.end())
        diagnostics.throw_at(name, runir::kr::UndefinedSymbolError("feature", name.text));
    return it->second;
}

template<typename FeatureTag, typename ObservationTag, typename Repository, typename Builder>
auto make_condition(Repository& repository, Builder& builder, urd::index<runir::kr::features::Feature<FeatureTag>> feature)
{
    auto concrete_data = builder.template checkout<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>>();
    concrete_data->feature = feature;
    return urd::detail::as_member<urd::child_variant<runir::kr::policy::ConditionTypes, Repository>>(
        repository.insert(*concrete_data, builder).first);
}

template<typename FeatureTag, typename ObservationTag, typename Repository, typename Builder>
auto make_effect(Repository& repository, Builder& builder, urd::index<runir::kr::features::Feature<FeatureTag>> feature)
{
    auto concrete_data = builder.template checkout<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>>();
    concrete_data->feature = feature;
    return urd::detail::as_member<urd::child_variant<runir::kr::policy::EffectTypes, Repository>>(
        repository.insert(*concrete_data, builder).first);
}

template<typename Repository, typename Builder>
auto parse_condition(
    Repository& repository,
    Builder& builder,
    const runir::kr::policy::ast::Condition& condition,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>>, urd::stable_refs>& boolean_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>>>, urd::stable_refs>& numerical_features,
    const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    return boost::apply_visitor(
        [&]<typename Observation>([[maybe_unused]] const Observation& observation)
        {
            if constexpr (std::same_as<Observation, runir::kr::policy::ast::Positive>)
            {
                return make_condition<runir::kr::description_logic::BooleanTag, runir::kr::policy::Positive>(
                    repository,
                    builder,
                    require_feature(boolean_features, condition.feature, diagnostics));
            }
            else if constexpr (std::same_as<Observation, runir::kr::policy::ast::Negative>)
            {
                return make_condition<runir::kr::description_logic::BooleanTag, runir::kr::policy::Negative>(
                    repository,
                    builder,
                    require_feature(boolean_features, condition.feature, diagnostics));
            }
            else if constexpr (std::same_as<Observation, runir::kr::policy::ast::EqualZero>)
            {
                return make_condition<runir::kr::description_logic::NumericalTag, runir::kr::policy::EqualZero>(
                    repository,
                    builder,
                    require_feature(numerical_features, condition.feature, diagnostics));
            }
            else if constexpr (std::same_as<Observation, runir::kr::policy::ast::GreaterZero>)
            {
                return make_condition<runir::kr::description_logic::NumericalTag, runir::kr::policy::GreaterZero>(
                    repository,
                    builder,
                    require_feature(numerical_features, condition.feature, diagnostics));
            }
        },
        condition.observation.get());
}

template<typename Repository, typename Builder>
auto parse_effect(
    Repository& repository,
    Builder& builder,
    const runir::kr::policy::ast::Effect& effect,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>>, urd::stable_refs>& boolean_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>>>, urd::stable_refs>& numerical_features,
    const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    return boost::apply_visitor(
        [&]<typename Observation>([[maybe_unused]] const Observation& observation)
        {
            if constexpr (std::same_as<Observation, runir::kr::policy::ast::Positive>)
            {
                return make_effect<runir::kr::description_logic::BooleanTag, runir::kr::policy::Positive>(repository,
                                                                                           builder,
                                                                                           require_feature(boolean_features, effect.feature, diagnostics));
            }
            else if constexpr (std::same_as<Observation, runir::kr::policy::ast::Negative>)
            {
                return make_effect<runir::kr::description_logic::BooleanTag, runir::kr::policy::Negative>(repository,
                                                                                           builder,
                                                                                           require_feature(boolean_features, effect.feature, diagnostics));
            }
            else if constexpr (std::same_as<Observation, runir::kr::policy::ast::Unchanged>)
            {
                if (boolean_features.contains(effect.feature.text) && numerical_features.contains(effect.feature.text))
                    diagnostics.throw_at(effect.feature, runir::kr::InvalidExpressionError("Ambiguous feature \"" + effect.feature.text + "\"."));
                if (boolean_features.contains(effect.feature.text))
                    return make_effect<runir::kr::description_logic::BooleanTag, runir::kr::policy::Unchanged>(repository,
                                                                                                builder,
                                                                                                require_feature(boolean_features, effect.feature, diagnostics));
                return make_effect<runir::kr::description_logic::NumericalTag, runir::kr::policy::Unchanged>(repository,
                                                                                              builder,
                                                                                              require_feature(numerical_features, effect.feature, diagnostics));
            }
            else if constexpr (std::same_as<Observation, runir::kr::policy::ast::Increases>)
            {
                return make_effect<runir::kr::description_logic::NumericalTag, runir::kr::policy::Increases>(repository,
                                                                                              builder,
                                                                                              require_feature(numerical_features, effect.feature, diagnostics));
            }
            else if constexpr (std::same_as<Observation, runir::kr::policy::ast::Decreases>)
            {
                return make_effect<runir::kr::description_logic::NumericalTag, runir::kr::policy::Decreases>(repository,
                                                                                              builder,
                                                                                              require_feature(numerical_features, effect.feature, diagnostics));
            }
        },
        effect.observation.get());
}

template<typename Repository, typename Builder>
void append_conditions(
    Repository& repository,
    Builder& builder,
    const urd::Store<urd::sequence<runir::kr::policy::ast::Condition>>& observations,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>>, urd::stable_refs>& boolean_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>>>, urd::stable_refs>& numerical_features,
    const ygg::diagnostics::DiagnosticContext& diagnostics,
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::ConditionTypes, Repository>>>& result)
{
    result.reserve(result.size() + observations.size());
    for (const auto& observation : observations)
        result.push_back(parse_condition(repository, builder, observation, boolean_features, numerical_features, diagnostics));
}

template<typename Repository, typename Builder>
void append_effects(
    Repository& repository,
    Builder& builder,
    const urd::Store<urd::sequence<runir::kr::policy::ast::Effect>>& observations,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>>, urd::stable_refs>& boolean_features,
    const urd::Store<urd::map<std::string, urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>>>, urd::stable_refs>& numerical_features,
    const ygg::diagnostics::DiagnosticContext& diagnostics,
    urd::Store<urd::sequence<urd::child_variant<runir::kr::policy::EffectTypes, Repository>>>& result)
{
    result.reserve(result.size() + observations.size());
    for (const auto& observation : observations)
        result.push_back(parse_effect(repository, builder, observation, boolean_features, numerical_features, diagnostics));
}

}  // namespace runir::kr::parser::observations

#endif
