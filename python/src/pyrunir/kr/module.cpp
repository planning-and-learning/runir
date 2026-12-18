// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "pyrunir/kr/datalog/outputs/module.hpp"
#include "pyrunir/kr/datalog/module.hpp"
#include "pyrunir/kr/relational/outputs/module.hpp"
#include "pyrunir/kr/relational/expression/module.hpp"
#include "pyrunir/kr/relational/module.hpp"
#include "pyrunir/kr/description_logic/outputs/module.hpp"
#include "pyrunir/kr/description_logic/module.hpp"
#include "pyrunir/kr/features/module.hpp"
#include "pyrunir/kr/indexicals/outputs/module.hpp"
#include "pyrunir/kr/atoms/outputs/module.hpp"
#include "pyrunir/kr/measures/outputs/module.hpp"
#include "pyrunir/kr/arithmetic/outputs/module.hpp"
#include "pyrunir/kr/propositional/outputs/module.hpp"
#include "pyrunir/kr/policy/module.hpp"
#include "pyrunir/kr/classifier/module.hpp"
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

    auto relational = m.def_submodule("relational", "Relational operations, queries and their evaluation.");
    runir::kr::relational::bind_module_definitions(relational);
    auto relational_expression = relational.def_submodule("expression", "Relational expressions: queries over features, held by a policy repository.");
    runir::kr::relational::expression::bind_module_definitions(relational_expression);

    auto datalog = m.def_submodule("datalog", "Stratified Datalog programs and their evaluator.");
    runir::kr::datalog::bind_module_definitions(datalog);

    auto description_logic = m.def_submodule("description_logic");
    runir::kr::description_logic::bind_module_definitions(description_logic);

    // The policy language, whose types its serialization and the execution serialization use.
    auto policy = m.def_submodule("policy");
    runir::kr::policy::bind_module_definitions(policy);

    // The features, records of the features repository: inserted through its binding.
    auto features = m.def_submodule("features");
    runir::kr::features::bind_module_definitions(features);

    // The description logic's features, records of the features repository: inserted through its binding.
    auto description_logic_outputs = description_logic.def_submodule("outputs");
    auto repository = nb::borrow<runir::kr::features::RepositoryBinding>(nb::type<runir::kr::features::Repository>());
    runir::kr::description_logic::outputs::bind_module_definitions(description_logic_outputs, repository);

    // The registers and call arguments (the indexicals repository's records), and the indexical features (the policy
    // repository's).
    auto indexicals = m.def_submodule("indexicals");
    runir::kr::indexicals::bind_module_definitions(indexicals);
    auto indexicals_outputs = indexicals.def_submodule("outputs");
    runir::kr::indexicals::outputs::bind_module_definitions(indexicals_outputs, repository);

    // The relational features (queries) and their optimization: records of the policy repository.
    auto relational_outputs = relational.def_submodule("outputs");
    runir::kr::relational::outputs::bind_module_definitions(relational_outputs, repository);

    // The Datalog features and their programs: records of the policy repository.
    auto datalog_outputs = datalog.def_submodule("outputs");
    runir::kr::datalog::outputs::bind_module_definitions(datalog_outputs, repository);

    // The atoms (the atoms repository's records), and the atoms features (the features repository's).
    auto atoms = m.def_submodule("atoms");
    runir::kr::atoms::bind_module_definitions(atoms);
    auto atoms_outputs = atoms.def_submodule("outputs");
    runir::kr::atoms::outputs::bind_module_definitions(atoms_outputs, repository);

    // The measures (the measures repository's records), and the measure features (the policy repository's).
    auto measures = m.def_submodule("measures");
    runir::kr::measures::bind_module_definitions(measures);
    auto measures_outputs = measures.def_submodule("outputs");
    runir::kr::measures::outputs::bind_module_definitions(measures_outputs, repository);

    // The terms and arithmetic atoms, the propositions (their repositories' records), and their features (the policy
    // repository's).
    auto arithmetic = m.def_submodule("arithmetic");
    runir::kr::arithmetic::bind_module_definitions(arithmetic);
    auto arithmetic_outputs = arithmetic.def_submodule("outputs");
    runir::kr::arithmetic::outputs::bind_module_definitions(arithmetic_outputs, repository);
    auto propositional = m.def_submodule("propositional");
    runir::kr::propositional::bind_module_definitions(propositional);
    auto propositional_outputs = propositional.def_submodule("outputs");
    runir::kr::propositional::outputs::bind_module_definitions(propositional_outputs, repository);

    auto classifier = m.def_submodule("classifier");
    runir::kr::classifier::bind_module_definitions(classifier);

    runir::kr::relational::expression::bind_serialization();
    runir::kr::features::bind_serialization();
    runir::kr::policy::bind_serialization();
    runir::kr::classifier::bind_serialization();
    runir::kr::policy::bind_execution_serialization();
}

}  // namespace runir::kr
