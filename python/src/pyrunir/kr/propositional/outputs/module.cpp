// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/propositional/outputs/module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/propositional/outputs/syntax/feature_view.hpp>
#include <runir/kr/propositional/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::propositional::outputs
{

void bind_module_definitions(nb::module_& m)
{
    // Its concrete features (and output records), records of its own repository.
    auto repository = nb::borrow<nb::class_<runir::kr::propositional::Repository>>(nb::type<runir::kr::propositional::Repository>());
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_transform<ConcreteFeature, Categories>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, runir::kr::propositional::Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::propositional::outputs
