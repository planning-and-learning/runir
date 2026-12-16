// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/measures/adaptors/module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/measures/adaptors/syntax/feature_view.hpp>
#include <runir/kr/measures/syntax/repository.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::measures
{

/// The measures, read through the measures repository (nested in the policy repository).
void bind_module_definitions(nb::module_& m)
{
    nb::class_<Repository>(m, "Repository", "The measures (b_nonempty, n_count) of relation features.").def("layer", &Repository::layer);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, RepositoryTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, Repository>(m); });
}

}  // namespace runir::kr::measures

namespace runir::kr::measures::adaptors
{

void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_transform<ConcreteFeature, Categories>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, runir::kr::features::Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::measures::adaptors
