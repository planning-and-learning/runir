// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_PARSER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_PARSER_HPP_

#include "runir/kr/policy/declarations.hpp"

#include <string>
#include <tyr/formalism/planning/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::policy
{

ModuleView parse_module(const std::string& description, tyr::formalism::DomainView domain, Repository& repository);

ProgramView parse_program(const std::string& description, tyr::formalism::DomainView domain, Repository& repository);

urd::Store<urd::sequence<ModuleView>>
parse_modules(const urd::Store<urd::sequence<std::string>>& descriptions, tyr::formalism::DomainView domain, Repository& repository);

}  // namespace runir::kr::policy

#endif
