// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DOMAIN_CONTEXT_HPP_
#define RUNIR_KR_DOMAIN_CONTEXT_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr
{

struct DomainContext
{
    /// The policy language's records, the unsolvability classifiers among them, over the domain's DL constructors.
    runir::kr::policy::RepositoryPtr policy_repository;

    static DomainContextPtr create(const tyr::formalism::PlanningDomain& domain);

private:
    explicit DomainContext(const tyr::formalism::PlanningDomain& domain);
};

}  // namespace runir::kr

#endif
