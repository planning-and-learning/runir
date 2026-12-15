// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

namespace runir::kr::relational
{
void bind_query(nb::module_& m, QueryRepositoryBinding& repository)
{
    using AnyQuery = Query<>;
    urd::python::bind_record<AnyQuery, QueryRepository>(m);
    ygg::bind_insert<AnyQuery>(repository);
}

void bind_queries(nb::module_& m)
{
    auto repository = QueryRepositoryBinding(m, "QueryRepository", "Interns validated relational expressions without reading data.");
    repository.def(nb::init<>()).def("__len__", static_cast<std::size_t (QueryRepository::*)() const>(&QueryRepository::size));
    bind_query_input(m, repository);
    bind_query_empty(m, repository);
    bind_query_join(m, repository);
    bind_query_project(m, repository);
    bind_query_rename(m, repository);
    bind_query_select_equal(m, repository);
    bind_query_select_value(m, repository);
    bind_query_union(m, repository);
    bind_query_difference(m, repository);
    bind_query_generic_join(m, repository);
    bind_query_semijoin(m, repository);
    bind_query_antijoin(m, repository);
    bind_query(m, repository);
}
}  // namespace runir::kr::relational
