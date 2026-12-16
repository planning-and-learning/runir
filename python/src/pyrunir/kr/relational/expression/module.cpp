// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/relational/expression/module.hpp"

#include "pyrunir/kr/relational/expression/conversions.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/relational/expression/syntax/query_view.hpp>
#include <runir/kr/relational/expression/syntax/query_view.hpp>
#include <runir/kr/relational/expression/syntax/repository.hpp>
#include <runir/kr/relational/expression/syntax/syntactic_complexity.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::relational::expression
{

void bind_module_definitions(nb::module_& m)
{
    auto repository = nb::class_<Repository>(m, "Repository").def("layer", &Repository::layer);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, RepositoryTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::relational::expression
