// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/description_logic/syntax/input_data.hpp>
#include <runir/kr/description_logic/syntax/input_view.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/formatter.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::description_logic
{

void bind_input(nb::module_& m)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, CategoryTags>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
        {
            urd::python::bind_index<InputSlot<Category>>(m);
            urd::python::bind_record<Input<Category>, Repository>(m);
            // A module's register and call argument positions (their values' identifiers).
            urd::python::bind_index<ArgumentSlot<Category>>(m);
        });
    urd::python::bind_index<RegisterSlot<ConceptTag>>(m);
    urd::python::bind_index<RegisterSlot<RoleTag>>(m);
}

}  // namespace runir::kr::description_logic
