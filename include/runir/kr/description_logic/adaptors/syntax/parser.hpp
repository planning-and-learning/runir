// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_PARSER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_PARSER_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <string>
#include <yggdrasil/diagnostics/declarations.hpp>
#include <tyr/formalism/planning/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/elements/view.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::description_logic::adaptors
{

runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::description_logic::Repository& repository);

runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::description_logic::Repository& repository);

/// Parse a standalone expression in the scope of a module: registers and arguments may be referenced by their declared names.
/// The result is an anonymous feature (empty symbol) over the expression, so that it prints and evaluates with its inputs:
/// a Boolean or numerical expression is one of the propositional, arithmetic or measure language.
urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

urd::index_view<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

urd::index_view<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

}  // namespace runir::kr::description_logic::adaptors

#endif
