// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "observation.hpp"
#include "pyrunir/kr/ps/dl/binding_utils.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/database/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/ps/base/repository.hpp>
#include <runir/kr/ps/dl/compatibility.hpp>
#include <runir/kr/ps/dl/transition_evaluation_context.hpp>
#include <runir/kr/ps/family_traits.hpp>

namespace runir::kr::ps::base::dl
{

void bind_condition(nb::module_& m, RepositoryBinding& repository)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, runir::kr::ps::PsConditionTypes<runir::kr::BaseFamilyTag>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { bind_observation<T>(m, repository); });
}

}  // namespace runir::kr::ps::base::dl
