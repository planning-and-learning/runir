// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/dl/syntax/register_data.hpp>
#include <runir/kr/dl/syntax/register_view.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/formatter.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::dl
{

void bind_register(nb::module_& m)
{
    urd::python::bind_index<RegisterSlot<ConceptTag>>(m);
    urd::python::bind_index<RegisterSlot<RoleTag>>(m);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_list<Register<ConceptTag>, Register<RoleTag>>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, ConstructorRepository>(m); });
}

}  // namespace runir::kr::dl
