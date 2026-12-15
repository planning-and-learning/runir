// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/dl/syntax/argument_data.hpp>
#include <runir/kr/dl/syntax/argument_view.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/formatter.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::dl
{

void bind_argument(nb::module_& m)
{
    urd::python::bind_index<ArgumentSlot<ConceptTag>>(m);
    urd::python::bind_index<ArgumentSlot<RoleTag>>(m);
    urd::python::bind_index<ArgumentSlot<BooleanTag>>(m);
    urd::python::bind_index<ArgumentSlot<NumericalTag>>(m);
    boost::mp11::mp_for_each<
        boost::mp11::mp_transform<boost::mp11::mp_identity,
                                  boost::mp11::mp_list<Argument<ConceptTag>, Argument<RoleTag>, Argument<BooleanTag>, Argument<NumericalTag>>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, ConstructorRepository>(m); });
}

}  // namespace runir::kr::dl
