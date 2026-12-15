// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_CANONICALIZATION_HPP_
#define RUNIR_KR_POLICY_SYNTAX_CANONICALIZATION_HPP_

#include "runir/kr/policy/syntax/condition_data.hpp"
#include "runir/kr/policy/syntax/effect_data.hpp"
#include "runir/kr/policy/syntax/module_data.hpp"
#include "runir/kr/policy/syntax/program_data.hpp"
#include "runir/kr/policy/syntax/rule_data.hpp"
#include "runir/kr/features/syntax/feature_data.hpp"
#include "runir/kr/policy/syntax/memory_state_data.hpp"
#include "runir/kr/policy/syntax/module_symbol_data.hpp"
#include "runir/kr/policy/syntax/rule_variant_data.hpp"

#include <algorithm>
#include <urd/elements/canonical.hpp>

namespace runir::kr::policy
{

template<RuleKind Kind>
bool is_canonical(const urd::data<Rule<Kind>>& data) noexcept
{
    if constexpr (std::same_as<Kind, CruleTag>)
        return urd::is_canonical(data.conditions) && urd::is_canonical(data.effects) && urd::is_canonical(data.xconditions)
               && urd::is_canonical(data.xeffects);
    else if constexpr (EffectRuleKind<Kind>)
        return urd::is_canonical(data.conditions) && urd::is_canonical(data.effects);
    else
        return urd::is_canonical(data.conditions);
}

inline bool is_canonical(const urd::data<Module>& data) noexcept
{
    return urd::is_canonical(data.concept_features) && urd::is_canonical(data.role_features) && urd::is_canonical(data.boolean_features)
           && urd::is_canonical(data.numerical_features) && urd::is_canonical(data.query_features) && urd::is_canonical(data.memory_states)
           && urd::is_canonical(data.reset_pairs);
}

template<RuleKind Kind>
void canonicalize(urd::data<Rule<Kind>>& data)
{
    if constexpr (EffectRuleKind<Kind>)
    {
        urd::canonicalize(data.conditions);
        urd::canonicalize(data.effects);
        if constexpr (std::same_as<Kind, CruleTag>)
        {
            urd::canonicalize(data.xconditions);
            urd::canonicalize(data.xeffects);
        }
    }
    else
    {
        urd::canonicalize(data.conditions);
    }
}

inline void canonicalize(urd::data<Module>& data)
{
    urd::canonicalize(data.concept_features);
    urd::canonicalize(data.role_features);
    urd::canonicalize(data.boolean_features);
    urd::canonicalize(data.numerical_features);
    urd::canonicalize(data.query_features);
    urd::canonicalize(data.memory_states);
    for (auto& transitions : data.memory_transitions)
        urd::canonicalize(transitions);
    urd::canonicalize(data.reset_pairs);
}

}  // namespace runir::kr::policy

#endif
