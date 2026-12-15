// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/features/syntax/syntactic_complexity.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::features
{

void bind_module_definitions(nb::module_& m)
{
    auto repository = nb::borrow<RepositoryBinding>(nb::type<runir::kr::policy::Repository>());
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, FeatureCategories>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
        {
            urd::python::bind_record<Feature<Category>, runir::kr::policy::Repository>(m);
            ygg::bind_insert<Feature<Category>>(repository);
        });

    auto dl = m.def_submodule("dl");
    runir::kr::features::dl::bind_module_definitions(dl, repository);
}

}  // namespace runir::kr::features
