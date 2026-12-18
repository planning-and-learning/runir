// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/indexicals/outputs/module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/indexicals/outputs/syntax/feature_view.hpp>
#include <runir/kr/indexicals/syntax/repository.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::indexicals::outputs
{

void bind_module_definitions(nb::module_& m)
{
    // Its concrete features (and output records), records of its own repository.
    auto repository = nb::borrow<nb::class_<runir::kr::indexicals::Repository>>(nb::type<runir::kr::indexicals::Repository>());
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_transform<ConcreteFeature, Categories>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, runir::kr::indexicals::Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::indexicals::outputs
