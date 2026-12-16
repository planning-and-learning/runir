// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/datalog/adaptors/module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/datalog/adaptors/syntax/program_view.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::datalog::adaptors
{

void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository)
{
    using Types = boost::mp11::mp_append<RecordTypes, boost::mp11::mp_transform<ConcreteFeature, runir::kr::features::FeatureCategories>>;
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, Types>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, runir::kr::features::Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::datalog::adaptors
