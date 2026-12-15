// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/variant.h>
#include <pyrunir/kr/dl/evaluation_bindings.hpp>
#include <pyrunir/kr/dl/optimization_bindings.hpp>
#include <runir/kr/relational/syntax/formatter.hpp>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/constructor_view.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/formatter.hpp>
#include <runir/kr/dl/semantics/syntactic_complexity.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::dl
{
namespace
{

/// The constructor of Category: bind_record, and evaluate and optimize of its view.
template<CategoryTag Category>
void bind_constructor(nb::module_& m)
{
    using View = urd::index_view<Constructor<Category>, ConstructorRepository>;
    urd::python::bind_record<Constructor<Category>, ConstructorRepository>(m);
    runir::kr::python::bind_evaluate<View>(m);
    runir::kr::python::bind_optimize<View>(m);
}

}  // namespace

void bind_semantics_constructor(nb::module_& m)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, CategoryTags>>(
        [&]<typename Category>(boost::mp11::mp_identity<Category> /*category*/) { bind_constructor<Category>(m); });
}

}  // namespace runir::kr::dl
