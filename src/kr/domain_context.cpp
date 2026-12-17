// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/domain_context.hpp"

#include "runir/kr/classifier/syntax/repository.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <runir/kr/relational/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>

namespace runir::kr
{

DomainContextPtr DomainContext::create(const tyr::formalism::PlanningDomain& domain) { return DomainContextPtr(new DomainContext(domain)); }

DomainContext::DomainContext(const tyr::formalism::PlanningDomain& domain) :
    features_repository(std::make_shared<runir::kr::features::Repository>(domain.repository())),
    policy_repository(std::make_shared<runir::kr::policy::Repository>(features_repository)),
    classifier_repository(std::make_shared<runir::kr::classifier::Repository>(features_repository))
{
}

}  // namespace runir::kr
