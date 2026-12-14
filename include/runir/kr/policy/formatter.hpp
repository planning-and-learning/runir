// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_FORMATTER_HPP_
#define RUNIR_KR_POLICY_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/dl/formatter.hpp"

#include "runir/kr/policy/object_reference.hpp"

#include <fmt/format.h>
#include <optional>
#include <tyr/declarations.hpp>
#include <utility>
#include "runir/kr/declarations.hpp"
#include "runir/kr/policy/dl/declarations.hpp"
#include "runir/kr/policy/program_proof_graph.hpp"

// The features, conditions, effects and proof graph labels, as the parser reads them: each formatter's format is
// defined in src/kr/policy/formatter_feature.cpp and explicitly instantiated there for the policy repository. Rules,
// modules and programs are written by the formatters below.

/// A feature: as its concrete feature.
template<runir::kr::policy::dl::FeatureTag FeatureTag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::policy::Feature<FeatureTag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::policy::Feature<FeatureTag>, C>& value, fmt::format_context& context) const;
};

/// A feature over a DL expression, one section per line: (:boolean (:symbol s) (:expression e)).
template<runir::kr::policy::dl::FeatureTag FeatureTag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::policy::ConcreteFeature<FeatureTag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::policy::ConcreteFeature<FeatureTag>, C>& value,
                                         fmt::format_context& context) const;
};

/// A condition: (observation feature-symbol).
template<runir::kr::policy::dl::FeatureTag FeatureTag, runir::kr::policy::dl::ConditionObservationTag<FeatureTag> ObservationTag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::policy::ConcreteCondition<FeatureTag, ObservationTag>, C>& value,
                                         fmt::format_context& context) const;
};

/// An effect: (observation feature-symbol).
template<runir::kr::policy::dl::FeatureTag FeatureTag, runir::kr::policy::dl::EffectObservationTag<FeatureTag> ObservationTag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::policy::ConcreteEffect<FeatureTag, ObservationTag>, C>& value,
                                         fmt::format_context& context) const;
};

/// A proof graph's edge: rule=symbol, or rule=<none>.
template<>
struct fmt::formatter<urd::data<runir::kr::policy::ProgramProofEdgeLabel>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::data<runir::kr::policy::ProgramProofEdgeLabel>& value, fmt::format_context& context) const;
};

namespace runir::kr::policy
{
template<tyr::TaskKind Kind>
struct ProgramProofResults;
}  // namespace runir::kr::policy

// The policy language as its parser reads it: each formatter's format is defined in src/kr/policy/formatter.cpp and
// explicitly instantiated there for each rule kind and task kind. A rule, a module and a program are written one section
// per line, nested sections indented by four spaces.

/// An order direction: min or max.
template<>
struct fmt::formatter<runir::kr::policy::OrderDirection> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::policy::OrderDirection value, fmt::format_context& context) const;
};

/// A membership test's operation: belongs or not-belongs.
template<>
struct fmt::formatter<runir::kr::policy::ConditionOperation> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::policy::ConditionOperation value, fmt::format_context& context) const;
};

/// A membership change's operation: enter or exit.
template<>
struct fmt::formatter<runir::kr::policy::EffectOperation> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::policy::EffectOperation value, fmt::format_context& context) const;
};

/// An argument's position: its number.
template<>
struct fmt::formatter<runir::kr::policy::ArgumentPosition> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::policy::ArgumentPosition value, fmt::format_context& context) const;
};

/// A reset pair: (:prec before after).
template<>
struct fmt::formatter<runir::kr::policy::ResetPairView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ResetPairView& value, fmt::format_context& context) const;
};

namespace runir::kr::policy
{
/// Selects an x-condition's or x-effect's text with its arguments named as the concept rule names them (arg<position>
/// without one): std::pair { view, ArgumentNames<CruleView> { rule } }. A template, so that the concept rule's view is
/// instantiated only where it is formatted, after its view_mixin.
template<typename CruleView>
struct ArgumentNames
{
    std::optional<CruleView> rule;
};
}  // namespace runir::kr::policy

/// An x-condition or x-effect: (operation (:argument name) (:concept c)), or (:register (:concept r)) for its object.
template<typename X>
struct fmt::formatter<std::pair<urd::index_view<X, runir::kr::policy::Repository>,
                                runir::kr::policy::ArgumentNames<runir::kr::policy::RuleView<runir::kr::policy::CruleTag>>>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const std::pair<urd::index_view<X, runir::kr::policy::Repository>,
                                                         runir::kr::policy::ArgumentNames<runir::kr::policy::RuleView<runir::kr::policy::CruleTag>>>& value,
                                         fmt::format_context& context) const;
};

/// An x-condition on its own: its arguments arg<position>.
template<>
struct fmt::formatter<runir::kr::policy::XConditionView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::XConditionView& value, fmt::format_context& context) const;
};

/// An x-effect on its own: its arguments arg<position>.
template<>
struct fmt::formatter<runir::kr::policy::XEffectView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::XEffectView& value, fmt::format_context& context) const;
};

/// A rule: (:kind its conditions, its kind's sections, its effects), one per line.
template<runir::kr::policy::RuleKind Kind>
struct fmt::formatter<runir::kr::policy::RuleView<Kind>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::RuleView<Kind>& value, fmt::format_context& context) const;
};

/// A rule of any kind: as its concrete rule.
template<>
struct fmt::formatter<runir::kr::policy::RuleVariantView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::RuleVariantView& value, fmt::format_context& context) const;
};

/// A module: (:module its symbol, arguments, registers, entry, memory, features and rules), one per line.
template<>
struct fmt::formatter<runir::kr::policy::ModuleView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ModuleView& value, fmt::format_context& context) const;
};

/// A program: (:program its entry and its modules), one per line.
template<>
struct fmt::formatter<runir::kr::policy::ProgramView> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ProgramView& value, fmt::format_context& context) const;
};

/// A proof graph's vertex: state=... module=... initial=... goal=... alive=... unsolvable=...
template<tyr::TaskKind Kind>
struct fmt::formatter<urd::data<runir::kr::policy::ProgramProofVertexLabel<Kind>>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::data<runir::kr::policy::ProgramProofVertexLabel<Kind>>& value,
                                         fmt::format_context& context) const;
};

/// A proof search's outcome: ProgramProofResults(status=..., its graph's size, its state sets' sizes and statistics).
template<tyr::TaskKind Kind>
struct fmt::formatter<runir::kr::policy::ProgramProofResults<Kind>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ProgramProofResults<Kind>& value, fmt::format_context& context) const;
};

#endif
