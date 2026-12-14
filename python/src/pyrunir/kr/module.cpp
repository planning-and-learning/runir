// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "pyrunir/kr/datalog/module.hpp"
#include "pyrunir/kr/dl/module.hpp"
#include "pyrunir/kr/policy/module.hpp"
#include "pyrunir/kr/uns/module.hpp"
#include "pyrunir/module.hpp"
#include "runir/kr/errors.hpp"

#include <yggdrasil/python/diagnostics.hpp>

namespace runir::kr
{
namespace
{

void bind_errors(nb::module_& m)
{
    const nb::object semantic_error = nb::module_::import_("pyyggdrasil.diagnostics").attr("SemanticError");
    ygg::bind_diagnostic_exception<UndefinedSymbolError>(m, "UndefinedSymbolError", semantic_error.ptr());
    ygg::bind_diagnostic_exception<DuplicateDefinitionError>(m, "DuplicateDefinitionError", semantic_error.ptr());
    ygg::bind_diagnostic_exception<ArityMismatchError>(m, "ArityMismatchError", semantic_error.ptr());
    ygg::bind_diagnostic_exception<InvalidExpressionError>(m, "InvalidExpressionError", semantic_error.ptr());
}

}  // namespace

void bind_module_definitions(nb::module_& m)
{
    bind_errors(m);
    bind_domain_context(m);
    bind_task_context(m);

    auto datalog = m.def_submodule("datalog", "Relational operations, queries and their evaluation, and stratified Datalog.");
    runir::kr::datalog::bind_module_definitions(datalog);

    auto dl = m.def_submodule("dl");
    runir::kr::dl::bind_module_definitions(dl);

    // The policy language, then the classifiers of its repository, whose types its serialization and the execution
    // serialization use.
    auto policy = m.def_submodule("policy");
    runir::kr::policy::bind_module_definitions(policy);

    auto uns = m.def_submodule("uns");
    runir::kr::uns::bind_module_definitions(uns);

    runir::kr::policy::bind_serialization();
    runir::kr::policy::bind_execution_serialization();
}

}  // namespace runir::kr
