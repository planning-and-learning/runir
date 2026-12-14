// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/policy/dl/binding_utils.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/datalog/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/policy/repository.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::policy::dl
{

// One translation unit per kind: the three instantiations together need about 6 GB to compile.
void bind_features(nb::module_& m, RepositoryBinding& repository)
{
    runir::kr::python::bind_feature_views<runir::kr::dl::ConceptTag>(m, repository);
    runir::kr::python::bind_feature_views<runir::kr::dl::RoleTag>(m, repository);
    runir::kr::python::bind_feature_views<runir::kr::dl::BooleanTag>(m, repository);
    runir::kr::python::bind_feature_views<runir::kr::dl::NumericalTag>(m, repository);
    runir::kr::python::bind_feature_views<runir::kr::policy::dl::QueryFeature>(m, repository);
}

}  // namespace runir::kr::policy::dl
