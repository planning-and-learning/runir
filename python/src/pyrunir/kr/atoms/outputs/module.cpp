// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/atoms/outputs/module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/atoms/outputs/syntax/feature_view.hpp>
#include <runir/kr/atoms/syntax/repository.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::atoms
{

/// The atoms of predicates in the state or the goal, read through the atoms repository (nested in the features
/// repository).
void bind_module_definitions(nb::module_& m)
{
    nb::class_<Repository>(m, "Repository", "The atoms of predicates in the state or the goal.").def("layer", &Repository::layer);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, RepositoryTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, Repository>(m); });
}

}  // namespace runir::kr::atoms

namespace runir::kr::atoms::outputs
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

}  // namespace runir::kr::atoms::outputs
