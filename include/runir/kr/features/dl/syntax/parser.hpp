// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_SYNTAX_PARSER_HPP_
#define RUNIR_KR_FEATURES_DL_SYNTAX_PARSER_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <string>
#include <yggdrasil/diagnostics/declarations.hpp>
#include <tyr/formalism/planning/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::features::dl
{

runir::kr::dl::ConstructorView<runir::kr::dl::ConceptTag>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository);

runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository);

runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository);

runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, runir::kr::dl::ConstructorRepository& repository);

/// Parse a standalone expression in the scope of a module: registers and arguments may be referenced by their declared names.
runir::kr::dl::ConstructorView<runir::kr::dl::ConceptTag>
parse_concept(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

runir::kr::dl::ConstructorView<runir::kr::dl::RoleTag>
parse_role(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

runir::kr::dl::ConstructorView<runir::kr::dl::BooleanTag>
parse_boolean(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

runir::kr::dl::ConstructorView<runir::kr::dl::NumericalTag>
parse_numerical(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::ModuleView module, runir::kr::policy::Repository& repository);

}  // namespace runir::kr::features::dl

#endif
