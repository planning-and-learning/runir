// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <pyrunir/kr/dl/evaluation_bindings.hpp>
#include <pyrunir/kr/dl/optimization_bindings.hpp>
#include <runir/kr/relational/syntax/formatter.hpp>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/query_view.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/formatter.hpp>
#include <runir/kr/dl/semantics/syntactic_complexity.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::dl
{

void bind_semantics_query(nb::module_& m)
{
    using AnyQueryView = urd::index_view<Query<>, ConstructorRepository>;
    boost::mp11::mp_for_each<
        boost::mp11::mp_transform<boost::mp11::mp_identity,
                                  boost::mp11::mp_append<boost::mp11::mp_list<QueryColumn, QueryProjection<ConceptTag>, QueryProjection<RoleTag>, Query<>>,
                                                         QueryTypes,
                                                         boost::mp11::mp_list<DatalogProgram>>>>([&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
                                                                                                 { urd::python::bind_record<T, ConstructorRepository>(m); });
    runir::kr::python::bind_query_statistics(m);
    // The query of any operation is also evaluated and optimized.
    runir::kr::python::bind_evaluate<AnyQueryView>(m);
    runir::kr::python::bind_optimize<AnyQueryView>(m);
}

}  // namespace runir::kr::dl
