// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/description_logic/outputs/module.hpp"

#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/description_logic/outputs/syntax/feature_view.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/semantics/value_repository.hpp>
#include <runir/kr/features/syntax/feature_view.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/features/syntax/syntactic_complexity.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/relational/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::description_logic::outputs
{

void bind_module_definitions(nb::module_& m)
{
    // A DL feature is a relation: a concept (arity 1) or a role (arity 2).
    // Its concrete features (and output records), records of its own repository.
    auto repository = nb::borrow<nb::class_<runir::kr::description_logic::Repository>>(nb::type<runir::kr::description_logic::Repository>());
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_transform<ConcreteFeature, Categories>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, runir::kr::description_logic::Repository>(m);
            ygg::bind_insert<T>(repository);
        });
    bind_parser(m);
}

}  // namespace runir::kr::description_logic::outputs
