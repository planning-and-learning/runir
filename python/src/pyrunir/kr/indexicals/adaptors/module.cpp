// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/indexicals/adaptors/module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/indexicals/adaptors/syntax/feature_view.hpp>
#include <runir/kr/indexicals/syntax/repository.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::indexicals
{
namespace
{

template<typename Types>
void bind_records(nb::module_& m, runir::kr::features::RepositoryBinding& repository)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, Types>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, runir::kr::features::Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace

/// The registers and call arguments, read through the indexicals repository (nested in the policy repository).
void bind_module_definitions(nb::module_& m)
{
    nb::class_<Repository>(m, "Repository", "The registers and call arguments of modules.").def("layer", &Repository::layer);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, RepositoryTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, Repository>(m); });
}

}  // namespace runir::kr::indexicals

namespace runir::kr::indexicals::adaptors
{

void bind_module_definitions(nb::module_& m, runir::kr::features::RepositoryBinding& repository)
{
    runir::kr::indexicals::bind_records<boost::mp11::mp_transform<ConcreteFeature, runir::kr::features::FeatureCategories>>(m, repository);
}

}  // namespace runir::kr::indexicals::adaptors
