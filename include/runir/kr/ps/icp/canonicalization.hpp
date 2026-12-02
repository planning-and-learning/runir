// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_CANONICALIZATION_HPP_
#define RUNIR_KR_PS_ICP_CANONICALIZATION_HPP_

#include "runir/kr/ps/dl/condition_data.hpp"
#include "runir/kr/ps/dl/effect_data.hpp"
#include "runir/kr/ps/dl/feature_data.hpp"
#include "runir/kr/ps/feature_data.hpp"
#include "runir/kr/ps/icp/module_data.hpp"
#include "runir/kr/ps/icp/program_data.hpp"
#include "runir/kr/ps/icp/rule_data.hpp"
#include "runir/kr/ps/icp/xcondition_data.hpp"
#include "runir/kr/ps/icp/xeffect_data.hpp"
#include "runir/kr/ps/memory_state_data.hpp"
#include "runir/kr/ps/module_symbol_data.hpp"
#include "runir/kr/ps/rule_variant_data.hpp"

#include <algorithm>
#include <urd/elements/canonical.hpp>

namespace runir::kr::ps::icp
{

template<RuleKind Kind>
bool is_canonical(const urd::data<Rule<Kind>>& data) noexcept
{
    bool result = urd::is_canonical(data.conditions) && urd::is_canonical(data.effects);
    if constexpr (std::same_as<Kind, CruleTag>)
        result = result && urd::is_canonical(data.xconditions) && urd::is_canonical(data.xeffects);
    return result;
}

template<RuleKind Kind>
void canonicalize(urd::data<Rule<Kind>>& data)
{
    urd::canonicalize(data.conditions);
    urd::canonicalize(data.effects);
    if constexpr (std::same_as<Kind, CruleTag>)
    {
        urd::canonicalize(data.xconditions);
        urd::canonicalize(data.xeffects);
    }
}

inline bool is_canonical(const urd::data<Module>& data) noexcept
{
    return urd::is_canonical(data.concept_features) && urd::is_canonical(data.role_features) && urd::is_canonical(data.boolean_features)
           && urd::is_canonical(data.numerical_features) && urd::is_canonical(data.query_features) && urd::is_canonical(data.memory_states)
           && std::all_of(data.memory_transitions.begin(), data.memory_transitions.end(), [](const auto& row) { return urd::is_canonical(row); })
           && urd::is_canonical(data.reset_pairs);
}

inline void canonicalize(urd::data<Module>& data)
{
    urd::canonicalize(data.concept_features);
    urd::canonicalize(data.role_features);
    urd::canonicalize(data.boolean_features);
    urd::canonicalize(data.numerical_features);
    urd::canonicalize(data.query_features);
    urd::canonicalize(data.memory_states);
    for (auto& row : data.memory_transitions)
        urd::canonicalize(row);
    urd::canonicalize(data.reset_pairs);
}

}

#endif
