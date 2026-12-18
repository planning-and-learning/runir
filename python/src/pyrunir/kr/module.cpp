// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "pyrunir/kr/arithmetic/module.hpp"
#include "pyrunir/kr/atoms/module.hpp"
#include "pyrunir/kr/classifier/module.hpp"
#include "pyrunir/kr/datalog/module.hpp"
#include "pyrunir/kr/description_logic/module.hpp"
#include "pyrunir/kr/features/module.hpp"
#include "pyrunir/kr/indexicals/module.hpp"
#include "pyrunir/kr/measures/module.hpp"
#include "pyrunir/kr/policy/module.hpp"
#include "pyrunir/kr/propositional/module.hpp"
#include "pyrunir/kr/relational/expression/module.hpp"
#include "pyrunir/kr/relational/module.hpp"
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

    auto features = m.def_submodule("features");
    runir::kr::features::bind_module_definitions(features);

    auto atoms = m.def_submodule("atoms");
    runir::kr::atoms::bind_module_definitions(atoms);

    auto indexicals = m.def_submodule("indexicals");
    runir::kr::indexicals::bind_module_definitions(indexicals);

    auto description_logic = m.def_submodule("description_logic");
    runir::kr::description_logic::bind_module_definitions(description_logic);

    auto relational = m.def_submodule("relational");
    runir::kr::relational::bind_module_definitions(relational);

    auto datalog = m.def_submodule("datalog");
    runir::kr::datalog::bind_module_definitions(datalog);

    auto measures = m.def_submodule("measures");
    runir::kr::measures::bind_module_definitions(measures);

    auto arithmetic = m.def_submodule("arithmetic");
    runir::kr::arithmetic::bind_module_definitions(arithmetic);

    auto propositional = m.def_submodule("propositional");
    runir::kr::propositional::bind_module_definitions(propositional);

    auto policy = m.def_submodule("policy");
    runir::kr::policy::bind_module_definitions(policy);

    auto classifier = m.def_submodule("classifier");
    runir::kr::classifier::bind_module_definitions(classifier);

    runir::kr::relational::expression::bind_serialization();
    runir::kr::features::bind_serialization();
    runir::kr::policy::bind_serialization();
    runir::kr::classifier::bind_serialization();
    runir::kr::policy::bind_execution_serialization();
}

}  // namespace runir::kr
