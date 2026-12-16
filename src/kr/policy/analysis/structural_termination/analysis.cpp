// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module_detail.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/features/syntax/registers.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/repository.hpp>
#include <urd/bits.hpp>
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

/// Moves the bit of each feature in from_mask for which select(feature) holds to to_mask.
template<typename Features, typename Select>
void move_bits(const Features& features, std::uint64_t& from_mask, std::uint64_t& to_mask, const Select& select)
{
    auto position = std::size_t { 0 };
    for (const auto feature : features)
    {
        const auto bit = std::uint64_t { 1 } << position++;
        if ((from_mask & bit) && select(feature))
        {
            from_mask &= ~bit;
            to_mask |= bit;
        }
    }
}

/// A Binding rule's effects: it changes one register, so every feature that does not read it is unchanged.
template<typename Definition, runir::kr::description_logic::ValueCategoryTag Category>
void record_binding_effects(Definition definition, runir::kr::policy::detail::RuleProfile& profile, runir::kr::description_logic::RegisterIdentifier<Category> reg)
{
    const auto keeps = [&](const auto feature) { return !runir::kr::features::reads_register(feature, reg); };
    move_bits(definition.template features<runir::kr::description_logic::BooleanTag>(), profile.boolean_unconstrained_effects, profile.boolean_unchanged_effects, keeps);
    move_bits(definition.template features<runir::kr::description_logic::NumericalTag>(), profile.numerical_unconstrained_effects, profile.numerical_unchanged_effects, keeps);
}

/// A descend into a call's callee: the callee starts in the caller's state, so every feature is unchanged but those
/// that read an indexical, whose values differ between activations.
template<typename Definition>
void record_descend_effects(Definition definition, runir::kr::policy::detail::RuleProfile& profile)
{
    profile.boolean_positive_effects = profile.boolean_negative_effects = profile.boolean_unchanged_effects = 0;
    profile.numerical_increase_effects = profile.numerical_decrease_effects = profile.numerical_unchanged_effects = 0;
    urd::bitset_span<std::uint64_t>(&profile.boolean_unconstrained_effects, definition.template features<runir::kr::description_logic::BooleanTag>().size()).set();
    urd::bitset_span<std::uint64_t>(&profile.numerical_unconstrained_effects, definition.template features<runir::kr::description_logic::NumericalTag>().size()).set();
    const auto keeps = [](const auto feature) { return !runir::kr::features::reads_indexical(feature); };
    move_bits(definition.template features<runir::kr::description_logic::BooleanTag>(), profile.boolean_unconstrained_effects, profile.boolean_unchanged_effects, keeps);
    move_bits(definition.template features<runir::kr::description_logic::NumericalTag>(), profile.numerical_unconstrained_effects, profile.numerical_unchanged_effects, keeps);
}

template<typename MemoryStates>
std::size_t memory_position(const MemoryStates& memory_states, MemoryStateView memory_state)
{
    for (std::size_t position = 0; position < memory_states.size(); ++position)
        if (memory_states[static_cast<std::ptrdiff_t>(position)] == memory_state)
            return position;
    throw std::logic_error("structural_termination: rule references a memory state not listed in the module.");
}

/// Appends a module's rules to analysis, over the features of definition (the module, or its program), with its memory
/// states from memory_offset on; on_call(profile, call rule) for each call rule.
template<typename Definition, typename OnCall>
void append_rules(Definition definition, ModuleView module_, std::size_t memory_offset, Analysis& analysis, const OnCall& on_call)
{
    // Histories and concept rules terminate by what objects enter concepts, which this analysis does not see.
    if (module_.indexical())
        throw std::invalid_argument("structural_termination: no termination analysis for indexical rules (module with :reset-spo).");
    const auto memory_states = module_.memory_states();
    const auto num_booleans = definition.template features<runir::kr::description_logic::BooleanTag>().size();
    const auto num_numericals = definition.template features<runir::kr::description_logic::NumericalTag>().size();

    for (auto transition : module_.memory_transitions())
        for (auto rule : transition)
            std::visit(
                [&](auto concrete_rule) -> void
                {
                    using Kind = rule_kind_t<decltype(concrete_rule)>;
                    if constexpr (std::same_as<Kind, CruleTag>)
                        throw std::invalid_argument("structural_termination: no termination analysis for indexical rules (crule).");
                    // A Backtrack guard leads to no target: no qualitative transition.
                    if constexpr (TransitionRuleKind<Kind>)
                    {
                        auto profile = runir::kr::policy::detail::RuleProfile(num_booleans, num_numericals);
                        profile.source_memory_position = memory_offset + memory_position(memory_states, concrete_rule.source());
                        profile.target_memory_position = memory_offset + memory_position(memory_states, concrete_rule.target());
                        for (auto condition : concrete_rule.conditions())
                            std::visit([&](auto concrete) { policy::detail::record_condition(definition, profile, concrete); }, condition);
                        if constexpr (EffectRuleKind<Kind>)
                        {
                            for (auto effect : concrete_rule.effects())
                                std::visit([&](auto concrete) { policy::detail::record_effect(definition, profile, concrete); }, effect);
                        }
                        if constexpr (BindingRuleKind<Kind>)
                            record_binding_effects(definition, profile, concrete_rule.slot().identifier());
                        if constexpr (std::same_as<Kind, ControlTag>)
                            record_control_effects(profile);
                        // Other rules leave unmentioned features unconstrained (a Policy rule without effects: any
                        // transition; a Call rule's effects span the call to the return).
                        analysis.rules.push_back(rule);
                        analysis.policy.rule_profiles.push_back(profile);
                        if constexpr (std::same_as<Kind, CallTag>)
                            on_call(profile, concrete_rule);
                    }
                },
                rule.variant());
}

}  // namespace

Analysis analyze_module(ModuleView module_)
{
    auto analysis = Analysis { {},
                               runir::kr::policy::detail::QualitativePolicy(module_.memory_states().size(),
                                                                            module_.features<runir::kr::description_logic::BooleanTag>().size(),
                                                                            module_.features<runir::kr::description_logic::NumericalTag>().size()) };
    append_rules(module_, module_, 0, analysis, [](const auto&, const auto&) {});
    runir::kr::policy::detail::validate_policy(analysis.policy);
    return analysis;
}

ProgramAnalysis analyze_program(ProgramView program)
{
    const auto modules = program.modules();
    auto offsets = urd::Store<urd::sequence<std::size_t>> {};
    auto num_memory_states = std::size_t { 0 };
    for (const auto module_ : modules)
    {
        offsets.push_back(num_memory_states);
        num_memory_states += module_.memory_states().size();
    }

    auto result = ProgramAnalysis { Analysis { {},
                                               runir::kr::policy::detail::QualitativePolicy(num_memory_states,
                                                                                            program.features<runir::kr::description_logic::BooleanTag>().size(),
                                                                                            program.features<runir::kr::description_logic::NumericalTag>().size()) },
                                    0,
                                    {} };
    // The descend rules after all modules' rules: a call's profile into the callee's entry.
    auto descend_rules = urd::Store<urd::sequence<RuleVariantView>> {};
    auto descend_profiles = urd::Store<urd::sequence<runir::kr::policy::detail::RuleProfile>> {};
    for (std::size_t module_position = 0; module_position < modules.size(); ++module_position)
        append_rules(program,
                     modules[static_cast<std::ptrdiff_t>(module_position)],
                     offsets[module_position],
                     result.analysis,
                     [&](runir::kr::policy::detail::RuleProfile profile, auto call)
                     {
                         const auto callee = program.find_module(call.callee());
                         if (!callee)
                         {
                             result.unresolved_call_rules.push_back(result.analysis.rules[result.analysis.rules.size() - 1]);
                             return;
                         }
                         const auto callee_position = static_cast<std::size_t>(std::ranges::find(modules, *callee) - modules.begin());
                         profile.target_memory_position = offsets[callee_position] + memory_position(callee->memory_states(), callee->entry_memory_state());
                         record_descend_effects(program, profile);
                         descend_rules.push_back(result.analysis.rules[result.analysis.rules.size() - 1]);
                         descend_profiles.push_back(profile);
                     });
    result.first_descend = result.analysis.rules.size();
    for (std::size_t position = 0; position < descend_rules.size(); ++position)
    {
        result.analysis.rules.push_back(descend_rules[position]);
        result.analysis.policy.rule_profiles.push_back(descend_profiles[position]);
    }
    runir::kr::policy::detail::validate_policy(result.analysis.policy);
    return result;
}

}  // namespace runir::kr::policy::detail
