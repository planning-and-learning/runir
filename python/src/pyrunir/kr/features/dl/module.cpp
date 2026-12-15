// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/features/module.hpp"

#include "pyrunir/kr/features/dl/optimization_bindings.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/features/syntax/syntactic_complexity.hpp>
#include <runir/kr/features/dl/syntax/feature_view.hpp>
#include <runir/kr/features/syntax/feature_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::features::dl
{

void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository)
{
    using runir::kr::policy::Repository;
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, runir::kr::features::FeatureCategories>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
        {
            urd::python::bind_record<ConcreteFeature<Category>, Repository>(m);
            ygg::bind_insert<ConcreteFeature<Category>>(repository);
            runir::kr::python::bind_ps_optimize<Repository, urd::index_view<runir::kr::features::Feature<Category>, Repository>>(m);
        });
    bind_parser(m);
}

}  // namespace runir::kr::features::dl
