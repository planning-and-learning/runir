// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_ANALYSIS_INCOMPLETE_STRUCTURAL_TERMINATION_DATA_HPP_
#define RUNIR_KR_POLICY_ANALYSIS_INCOMPLETE_STRUCTURAL_TERMINATION_DATA_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"

#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include "runir/kr/features/syntax/feature_view.hpp"
#include <cstdint>
#include <variant>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::policy
{

enum class IncompleteStructuralTerminationStatus : std::uint8_t
{
    TERMINATING,
    UNKNOWN,
};

/// Why one elimination attempt for a surviving rule is blocked.
struct IncompleteBlockingReason
{
    /// The feature whose strict change (numerical) or flip (Boolean) the rule
    /// performs.
    std::variant<FeatureView<runir::kr::features::BooleanTag>, FeatureView<runir::kr::features::NumericalTag>> feature;
    /// The remaining rules that oppose the change and survive R3's
    /// marked-complementary-condition check; for a module, the opponents in the
    /// rule's final residual memory component.
    urd::Store<urd::sequence<RuleVariantView>> opposing_rules;
};

struct IncompleteSurvivingRule
{
    RuleVariantView rule;
    /// One entry per feature the rule changes strictly (numerical) or flips
    /// (Boolean); empty iff the rule performs no eliminating change at all.
    urd::Store<urd::sequence<IncompleteBlockingReason>> blocking_reasons;
};

/// The incomplete verdict on one module (policy).
struct IncompleteStructuralTerminationResult
{
    IncompleteStructuralTerminationStatus status = IncompleteStructuralTerminationStatus::TERMINATING;
    /// Rules internal to final cyclic residual (memory) components; empty iff terminating.
    urd::Store<urd::sequence<IncompleteSurvivingRule>> surviving_rules;

    [[nodiscard]] bool is_terminating() const noexcept { return status == IncompleteStructuralTerminationStatus::TERMINATING; }
};

}  // namespace runir::kr::policy

namespace runir::kr::policy
{

struct ProgramIncompleteStructuralTerminationResult
{
    runir::kr::policy::IncompleteStructuralTerminationStatus status = runir::kr::policy::IncompleteStructuralTerminationStatus::TERMINATING;
    urd::Store<urd::sequence<runir::kr::policy::IncompleteStructuralTerminationResult>> module_results;
    /// The call rules that may not return: those with an unknown callee, and the recursive ones the incomplete
    /// elimination does not remove from the recursion's qualitative policy (see the proof-search docs, call rules).
    urd::Store<urd::sequence<RuleVariantView>> recursive_call_rules;

    [[nodiscard]] bool is_terminating() const noexcept { return status == runir::kr::policy::IncompleteStructuralTerminationStatus::TERMINATING; }
};

}  // namespace runir::kr::policy

/// A module's incomplete result: terminating, or unknown with its number of surviving rules.
template<>
struct fmt::formatter<runir::kr::policy::IncompleteStructuralTerminationResult> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::IncompleteStructuralTerminationResult& value,
                                         fmt::format_context& context) const;
};

/// A program's incomplete result: its verdict, its number of modules and of recursive calls.
template<>
struct fmt::formatter<runir::kr::policy::ProgramIncompleteStructuralTerminationResult> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ProgramIncompleteStructuralTerminationResult& value, fmt::format_context& context) const;
};

#endif
