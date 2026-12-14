// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "detail.hpp"
#include "runir/kr/dl/repository.hpp"
#include "runir/kr/policy/repository.hpp"

#include <cstddef>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/repository.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/view.hpp>
#include <utility>
#include <variant>

namespace runir::kr::policy::dl::detail
{
namespace
{

template<runir::kr::dl::CategoryTag Category>
using RegisterConstructor = std::conditional_t<std::same_as<Category, runir::kr::dl::ConceptTag>,
                                               runir::kr::dl::Concept<runir::kr::dl::SemanticFamily, runir::kr::dl::RegisterTag>,
                                               runir::kr::dl::Role<runir::kr::dl::SemanticFamily, runir::kr::dl::RegisterTag>>;

template<runir::kr::dl::CategoryTag Category>
using RegisterConstructorView = urd::index_view<RegisterConstructor<Category>, runir::kr::dl::ConstructorRepository>;

/// A view of a record that declares its fields (urd::Fields).
template<typename V>
concept RecordView = requires { typename urd::record_of<V>; } && urd::HasFields<urd::record_of<V>>;

/// A range of children: any range but text.
template<typename T>
concept ChildRange = std::ranges::range<T> && !std::same_as<std::remove_cvref_t<std::ranges::range_value_t<T>>, char>;

template<typename T>
inline constexpr bool is_variant = false;
template<typename... Ts>
inline constexpr bool is_variant<std::variant<Ts...>> = true;

/// Whether `value` refers to the register `reg`: a register constructor of it; a record through any of its fields; a
/// variant through its alternative; a range through any element. Anything else (a number, a name, a planning symbol)
/// holds no record.
template<runir::kr::dl::CategoryTag Category, typename Value>
bool references_register(const Value& value, runir::kr::dl::RegisterIdentifier<Category> reg)
{
    if constexpr (std::same_as<Value, RegisterConstructorView<Category>>)
        return value.slot().identifier() == reg;
    else if constexpr (is_variant<Value>)
        return std::visit([&](const auto& child) { return references_register<Category>(child, reg); }, value);
    else if constexpr (RecordView<Value>)
    {
        auto result = false;
        urd::for_each_field<urd::record_of<Value>>([&]<typename F>()
                                                   { result = result || references_register<Category>(value.template member<F::member>(), reg); });
        return result;
    }
    else if constexpr (ChildRange<Value>)
    {
        for (const auto& child : value)
            if (references_register<Category>(child, reg))
                return true;
        return false;
    }
    else
        return false;
}

template<typename FeatureTag, typename C, runir::kr::dl::CategoryTag Category>
bool feature_references_register(urd::index_view<runir::kr::policy::Feature<FeatureTag>, C> feature,
                                 runir::kr::dl::RegisterIdentifier<Category> reg)
{
    return std::visit([&](auto concrete) { return references_register(concrete.feature(), reg); }, feature.variant());
}

/// A Control move's effects: it keeps the planning state, the registers and the arguments, so every feature unchanged.
void record_control_effects(runir::kr::policy::detail::RuleProfile& profile)
{
    profile.boolean_unchanged_effects |= profile.boolean_unconstrained_effects;
    profile.boolean_unconstrained_effects = 0;
    profile.numerical_unchanged_effects |= profile.numerical_unconstrained_effects;
    profile.numerical_unconstrained_effects = 0;
}

template<runir::kr::dl::CategoryTag Category>
void record_binding_effects(ModuleView module_, runir::kr::policy::detail::RuleProfile& profile, runir::kr::dl::RegisterIdentifier<Category> reg)
{
    const auto booleans = module_.features<runir::kr::dl::BooleanTag>();
    const auto numericals = module_.features<runir::kr::dl::NumericalTag>();
    for (std::size_t position = 0; position < booleans.size(); ++position)
        if ((profile.boolean_unconstrained_effects & (std::uint64_t { 1 } << position))
            && !feature_references_register(booleans[static_cast<std::ptrdiff_t>(position)], reg))
        {
            profile.boolean_unconstrained_effects &= ~(std::uint64_t { 1 } << position);
            profile.boolean_unchanged_effects |= std::uint64_t { 1 } << position;
        }

    for (std::size_t position = 0; position < numericals.size(); ++position)
        if ((profile.numerical_unconstrained_effects & (std::uint64_t { 1 } << position))
            && !feature_references_register(numericals[static_cast<std::ptrdiff_t>(position)], reg))
        {
            profile.numerical_unconstrained_effects &= ~(std::uint64_t { 1 } << position);
            profile.numerical_unchanged_effects |= std::uint64_t { 1 } << position;
        }
}

}  // namespace

Analysis analyze_module(ModuleView module_)
{
    // Histories and concept rules terminate by what objects enter concepts, which this analysis does not see.
    if (module_.indexical())
        throw std::invalid_argument("structural_termination: no termination analysis for indexical rules (module with :reset-spo).");
    const auto memory_states = module_.memory_states();

    const auto booleans = module_.features<runir::kr::dl::BooleanTag>();
    const auto numericals = module_.features<runir::kr::dl::NumericalTag>();
    auto policy = runir::kr::policy::detail::QualitativePolicy(memory_states.size(), booleans.size(), numericals.size());
    auto analysis = Analysis { {}, std::move(policy) };
    const auto memory_position = [&](MemoryStateView memory_state)
    {
        for (std::size_t position = 0; position < memory_states.size(); ++position)
            if (memory_states[static_cast<std::ptrdiff_t>(position)] == memory_state)
                return position;
        throw std::logic_error("structural_termination: rule references a memory state not listed in the module.");
    };

    for (auto transition : module_.memory_transitions())
        for (auto rule : transition)
            std::visit(
                [&](auto concrete_rule)
                {
                    using Kind = rule_kind_t<decltype(concrete_rule)>;
                    if constexpr (std::same_as<Kind, CruleTag>)
                        throw std::invalid_argument("structural_termination: no termination analysis for indexical rules (crule).");
                    // A Backtrack guard leads to no target: no qualitative transition.
                    if constexpr (TransitionRuleKind<Kind>)
                    {
                        auto profile = runir::kr::policy::detail::RuleProfile(booleans.size(), numericals.size());
                        profile.source_memory_position = memory_position(concrete_rule.source());
                        profile.target_memory_position = memory_position(concrete_rule.target());
                        for (auto condition : concrete_rule.conditions())
                            std::visit([&](auto concrete) { policy::detail::record_condition(module_, profile, concrete); }, condition);
                        if constexpr (EffectRuleKind<Kind>)
                        {
                            for (auto effect : concrete_rule.effects())
                                std::visit([&](auto concrete) { policy::detail::record_effect(module_, profile, concrete); }, effect);
                        }
                        if constexpr (BindingRuleKind<Kind>)
                            record_binding_effects(module_, profile, concrete_rule.slot().identifier());
                        if constexpr (std::same_as<Kind, ControlTag>)
                            record_control_effects(profile);
                        // Other rules leave unmentioned features unconstrained (a Policy rule without effects: any
                        // transition).
                        // Call rules have no effect entries.
                        analysis.rules.push_back(rule);
                        analysis.policy.rule_profiles.push_back(profile);
                    }
                },
                rule.variant());

    runir::kr::policy::detail::validate_policy(analysis.policy);
    return analysis;
}

}  // namespace runir::kr::policy::dl::detail
