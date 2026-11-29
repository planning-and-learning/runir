// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DOMAIN_CONTEXT_HPP_
#define RUNIR_KR_DOMAIN_CONTEXT_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/ps/base/declarations.hpp"
#include "runir/kr/ps/ext/declarations.hpp"
#include "runir/kr/ps/icp/declarations.hpp"
#include "runir/kr/uns/declarations.hpp"

#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr
{

struct DomainContext
{
    /// Declared first: every language shares its DL constructor repository.
    runir::kr::ps::ext::RepositoryPtr ext_repository;
    runir::kr::ps::base::RepositoryPtr base_repository;
    runir::kr::ps::icp::RepositoryPtr icp_repository;
    runir::kr::uns::RepositoryPtr uns_repository;

    static DomainContextPtr create(const tyr::formalism::PlanningDomain& domain);

private:
    explicit DomainContext(const tyr::formalism::PlanningDomain& domain);
};

}  // namespace runir::kr

#endif
