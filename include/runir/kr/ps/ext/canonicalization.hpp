// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_CANONICALIZATION_HPP_
#define RUNIR_KR_PS_EXT_CANONICALIZATION_HPP_

#include "runir/kr/ps/dl/condition_data.hpp"
#include "runir/kr/ps/dl/effect_data.hpp"
#include "runir/kr/ps/ext/module_data.hpp"
#include "runir/kr/ps/ext/program_data.hpp"
#include "runir/kr/ps/ext/rule_data.hpp"
#include "runir/kr/ps/feature_data.hpp"
#include "runir/kr/ps/memory_state_data.hpp"
#include "runir/kr/ps/module_symbol_data.hpp"
#include "runir/kr/ps/rule_variant_data.hpp"

#include <algorithm>
#include <urd/elements/canonical.hpp>

namespace runir::kr::ps::ext
{

template<RuleKind Kind>
bool is_canonical(const urd::data<Rule<Kind>>& data) noexcept
{
    if constexpr (BindingRuleKind<Kind> || std::same_as<Kind, SketchTag> || std::same_as<Kind, DoTag> || std::same_as<Kind, ActionTag>)
        return urd::is_canonical(data.conditions) && urd::is_canonical(data.effects);
    else if constexpr (std::same_as<Kind, CallTag> || std::same_as<Kind, BacktrackTag>)
        return urd::is_canonical(data.conditions);
}

inline bool is_canonical(const urd::data<Module>& data) noexcept
{
    return urd::is_canonical(data.concept_features) && urd::is_canonical(data.role_features) && urd::is_canonical(data.boolean_features)
           && urd::is_canonical(data.numerical_features) && urd::is_canonical(data.query_features) && urd::is_canonical(data.memory_states);
}

template<RuleKind Kind>
void canonicalize(urd::data<Rule<Kind>>& data)
{
    if constexpr (BindingRuleKind<Kind> || std::same_as<Kind, SketchTag> || std::same_as<Kind, DoTag> || std::same_as<Kind, ActionTag>)
    {
        urd::canonicalize(data.conditions);
        urd::canonicalize(data.effects);
    }
    else if constexpr (std::same_as<Kind, CallTag> || std::same_as<Kind, BacktrackTag>)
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
}

}  // namespace runir::kr::ps::ext

#endif
