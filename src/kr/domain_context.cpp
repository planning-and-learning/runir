// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/domain_context.hpp"

#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <runir/kr/relational/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>

namespace runir::kr
{

DomainContextPtr DomainContext::create(const tyr::formalism::PlanningDomain& domain) { return DomainContextPtr(new DomainContext(domain)); }

DomainContext::DomainContext(const tyr::formalism::PlanningDomain& domain) :
    policy_repository(std::make_shared<runir::kr::policy::Repository>(domain.repository()))
{
}

}  // namespace runir::kr
