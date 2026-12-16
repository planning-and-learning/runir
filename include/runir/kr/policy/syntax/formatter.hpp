// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_FORMATTER_HPP_

#include <yggdrasil/formatting/without_format_spec.hpp>
#include "runir/kr/features/syntax/formatter.hpp"
#include "runir/kr/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/policy/analysis/incomplete_structural_termination_data.hpp"
#include "runir/kr/policy/syntax/object_reference.hpp"
#include "runir/kr/policy/semantics/program_proof_graph.hpp"
#include "runir/kr/policy/analysis/structural_termination_data.hpp"

#include <fmt/format.h>
#include <optional>
#include <tyr/declarations.hpp>
#include <utility>

// The alternate form of an x-condition or x-effect (their own formatters are declared with their views): defined in
// src/kr/policy/syntax/formatter.cpp.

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

/// An x-condition or x-effect: (operation (:argument name) (:relation c)), or (:register r) for its object.
template<typename X>
struct fmt::formatter<std::pair<urd::index_view<X, runir::kr::policy::Repository>,
                                runir::kr::policy::ArgumentNames<runir::kr::policy::RuleView<runir::kr::policy::CruleTag>>>> :
    ygg::without_format_spec
{
    fmt::format_context::iterator format(const std::pair<urd::index_view<X, runir::kr::policy::Repository>,
                                                         runir::kr::policy::ArgumentNames<runir::kr::policy::RuleView<runir::kr::policy::CruleTag>>>& value,
                                         fmt::format_context& context) const;
};

#endif
