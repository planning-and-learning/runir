// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/ps/dl/binding_utils.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/database/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/state_evaluation_context.hpp>
#include <runir/kr/ps/dl/evaluation.hpp>
#include <runir/kr/uns/repository.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::uns::dl
{

void bind_boolean_feature(nb::module_& m, RepositoryBinding& repository)
{
    using Feature = runir::kr::ps::Feature<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>;
    using ConcreteFeature = runir::kr::ps::ConcreteFeature<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>;
    runir::kr::python::bind_feature_views<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>(m, repository);
    runir::kr::python::bind_feature_evaluate<urd::index_view<Feature, Repository>>(m);
    runir::kr::python::bind_feature_evaluate<urd::index_view<ConcreteFeature, Repository>>(m);
}

}  // namespace runir::kr::uns::dl
