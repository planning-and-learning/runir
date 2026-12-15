// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/kr/features/dl/optimization_bindings.hpp"
#include "pyrunir/kr/policy/conversions.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/vector.h>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/program_data.hpp>
#include <runir/kr/policy/syntax/program_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/syntax/syntactic_complexity.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::policy
{

void bind_program(nb::module_& m, RepositoryBinding& repository)
{
    urd::python::bind_record<Program, Repository>(m);
    runir::kr::python::bind_ps_optimize<Repository, ProgramView>(m);
    ygg::bind_insert<Program>(repository);
}

}  // namespace runir::kr::policy
