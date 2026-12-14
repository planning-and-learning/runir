// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_INCOMPLETE_STRUCTURAL_TERMINATION_DATA_HPP_
#define RUNIR_KR_POLICY_DL_INCOMPLETE_STRUCTURAL_TERMINATION_DATA_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/repository.hpp"
#include "runir/kr/policy/rule_variant_view.hpp"

#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include "runir/kr/policy/feature_view.hpp"
#include <cstdint>
#include <variant>

namespace runir::kr::policy::dl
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
    std::variant<FeatureView<runir::kr::dl::BooleanTag>, FeatureView<runir::kr::dl::NumericalTag>> feature;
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

}  // namespace runir::kr::policy::dl

namespace runir::kr::policy::dl
{

struct ProgramIncompleteStructuralTerminationResult
{
    runir::kr::policy::dl::IncompleteStructuralTerminationStatus status = runir::kr::policy::dl::IncompleteStructuralTerminationStatus::TERMINATING;
    urd::Store<urd::sequence<runir::kr::policy::dl::IncompleteStructuralTerminationResult>> module_results;
    urd::Store<urd::sequence<RuleVariantView>> recursive_call_rules;

    [[nodiscard]] bool is_terminating() const noexcept { return status == runir::kr::policy::dl::IncompleteStructuralTerminationStatus::TERMINATING; }
};

}  // namespace runir::kr::policy::dl

#endif
