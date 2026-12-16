// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/description_logic/inputs/syntax/input_data.hpp>
#include <runir/kr/description_logic/inputs/syntax/input_view.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/inputs/syntax/input_view.hpp>
#include <runir/kr/description_logic/semantics/constructor_view.hpp>
#include <runir/kr/description_logic/semantics/denotation_view.hpp>
#include <runir/kr/description_logic/syntax/formatter.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::description_logic
{

void bind_input(nb::module_& m)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, CategoryTags>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/)
        {
            urd::python::bind_index<InputSlot<Category>>(m);
            urd::python::bind_record<inputs::Input<Category>, Repository>(m);
        });
}

}  // namespace runir::kr::description_logic
