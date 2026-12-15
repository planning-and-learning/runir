// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module_detail.hpp"
#include "runir/kr/dl/syntax/repository.hpp"
#include "runir/kr/features/syntax/registers.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <cstddef>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/repository.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/view.hpp>
#include <utility>
#include <variant>

namespace runir::kr::policy::detail
{
namespace
{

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
            && !runir::kr::features::reads_register(booleans[static_cast<std::ptrdiff_t>(position)], reg))
        {
            profile.boolean_unconstrained_effects &= ~(std::uint64_t { 1 } << position);
            profile.boolean_unchanged_effects |= std::uint64_t { 1 } << position;
        }

    for (std::size_t position = 0; position < numericals.size(); ++position)
        if ((profile.numerical_unconstrained_effects & (std::uint64_t { 1 } << position))
            && !runir::kr::features::reads_register(numericals[static_cast<std::ptrdiff_t>(position)], reg))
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

}  // namespace runir::kr::policy::detail
