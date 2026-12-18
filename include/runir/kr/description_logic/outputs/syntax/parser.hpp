// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_PARSER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_PARSER_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <string>
#include <tyr/formalism/planning/declarations.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>
#include <yggdrasil/diagnostics/declarations.hpp>

namespace runir::kr::description_logic::outputs
{

runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::features::Repository& repository);

runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::features::Repository& repository);

/// Parse a standalone expression in the scope of a module: registers and arguments may be referenced by their declared names.
/// The result is an anonymous feature (empty symbol) over the expression, so that it prints and evaluates with its inputs:
/// a Boolean or numerical expression is one of the propositional, arithmetic or measure language.
runir::kr::features::FeatureView<runir::kr::features::RelationTag> parse_concept(const std::string& description,
                                                                                 tyr::formalism::DomainView domain,
                                                                                 runir::kr::policy::ModuleView module,
                                                                                 runir::kr::policy::Repository& repository);

runir::kr::features::FeatureView<runir::kr::features::RelationTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

runir::kr::features::FeatureView<runir::kr::features::BooleanTag> parse_boolean(const std::string& description,
                                                                                tyr::formalism::DomainView domain,
                                                                                runir::kr::policy::ModuleView module,
                                                                                runir::kr::policy::Repository& repository);

runir::kr::features::FeatureView<runir::kr::features::NumericalTag> parse_numerical(const std::string& description,
                                                                                    tyr::formalism::DomainView domain,
                                                                                    runir::kr::policy::ModuleView module,
                                                                                    runir::kr::policy::Repository& repository);

}  // namespace runir::kr::description_logic::outputs

#endif
