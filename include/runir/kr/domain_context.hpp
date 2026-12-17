// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DOMAIN_CONTEXT_HPP_
#define RUNIR_KR_DOMAIN_CONTEXT_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/classifier/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr
{

struct DomainContext
{
    /// The features of the domain, shared by its policies and classifiers.
    runir::kr::features::RepositoryPtr features_repository;
    /// The policy language's records, over the features repository.
    runir::kr::policy::RepositoryPtr policy_repository;
    /// The unsolvability classifiers' records, over the features repository.
    runir::kr::classifier::RepositoryPtr classifier_repository;

    static DomainContextPtr create(const tyr::formalism::PlanningDomain& domain);

private:
    explicit DomainContext(const tyr::formalism::PlanningDomain& domain);
};

}  // namespace runir::kr

#endif
