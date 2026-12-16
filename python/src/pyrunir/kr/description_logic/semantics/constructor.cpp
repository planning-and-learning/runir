// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/variant.h>
#include <pyrunir/kr/description_logic/evaluation_bindings.hpp>
#include <runir/kr/relational/syntax/query.hpp>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/constructor_view.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/inputs/syntax/input_view.hpp>
#include <runir/kr/description_logic/semantics/constructor_view.hpp>
#include <runir/kr/description_logic/semantics/denotation_view.hpp>
#include <runir/kr/description_logic/syntax/formatter.hpp>
#include <runir/kr/description_logic/semantics/syntactic_complexity.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::description_logic
{
namespace
{

/// The constructor of Category: bind_record, and evaluate of its view.
template<CategoryTag Category>
void bind_constructor(nb::module_& m)
{
    using View = urd::index_view<Constructor<Category>, Repository>;
    urd::python::bind_record<Constructor<Category>, Repository>(m);
    runir::kr::python::bind_evaluate<View>(m);
}

}  // namespace

void bind_semantics_constructor(nb::module_& m)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, CategoryTags>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/) { bind_constructor<Category>(m); });
}

}  // namespace runir::kr::description_logic
