// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/ps/ext/dl/bindings.hpp"
#include "pyrunir/module.hpp"

#include <cstddef>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/ps/ext/dl/formatter.hpp>
#include <runir/kr/ps/ext/dl/incomplete_structural_termination.hpp>
#include <runir/kr/ps/ext/dl/structural_termination.hpp>
#include <runir/kr/ps/ext/formatter.hpp>
#include <runir/kr/ps/ext/repository.hpp>
#include <urd/dot.hpp>
#include <urd/python/graphs.hpp>
#include <vector>
#include <vefr/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::ps::ext::dl
{

void bind_structural_termination(nb::module_& m)
{
    using namespace nb::literals;
    nb::enum_<StructuralTerminationStatus>(m, "StructuralTerminationStatus")
        .value("TERMINATING", StructuralTerminationStatus::TERMINATING)
        .value("NON_TERMINATING", StructuralTerminationStatus::NON_TERMINATING);

    nb::class_<runir::kr::ps::dl::IncompleteBlockingReason<runir::kr::ExtFamilyTag>>(m, "IncompleteBlockingReason")
        .def_ro("feature", &runir::kr::ps::dl::IncompleteBlockingReason<runir::kr::ExtFamilyTag>::feature)
        .def_ro("opposing_rules", &runir::kr::ps::dl::IncompleteBlockingReason<runir::kr::ExtFamilyTag>::opposing_rules);

    nb::class_<runir::kr::ps::dl::IncompleteSurvivingRule<runir::kr::ExtFamilyTag>>(m, "IncompleteSurvivingRule")
        .def_ro("rule", &runir::kr::ps::dl::IncompleteSurvivingRule<runir::kr::ExtFamilyTag>::rule)
        .def_ro("blocking_reasons", &runir::kr::ps::dl::IncompleteSurvivingRule<runir::kr::ExtFamilyTag>::blocking_reasons);

    nb::class_<runir::kr::ps::dl::IncompleteStructuralTerminationResult<runir::kr::ExtFamilyTag>>(m, "ModuleIncompleteStructuralTerminationResult")
        .def_ro("status", &runir::kr::ps::dl::IncompleteStructuralTerminationResult<runir::kr::ExtFamilyTag>::status)
        .def_ro("surviving_rules", &runir::kr::ps::dl::IncompleteStructuralTerminationResult<runir::kr::ExtFamilyTag>::surviving_rules)
        .def("is_terminating", &runir::kr::ps::dl::IncompleteStructuralTerminationResult<runir::kr::ExtFamilyTag>::is_terminating);

    nb::class_<ProgramIncompleteStructuralTerminationResult>(m, "ProgramIncompleteStructuralTerminationResult")
        .def_ro("status", &ProgramIncompleteStructuralTerminationResult::status)
        .def_ro("module_results", &ProgramIncompleteStructuralTerminationResult::module_results)
        .def_ro("recursive_call_rules", &ProgramIncompleteStructuralTerminationResult::recursive_call_rules)
        .def("is_terminating", &ProgramIncompleteStructuralTerminationResult::is_terminating);

    auto vertex_label = nb::class_<ModulePolicyGraphVertexLabel>(m, "ModulePolicyGraphVertexLabel")
                            .def_ro("boolean_values", &ModulePolicyGraphVertexLabel::boolean_values)
                            .def_ro("numerical_values", &ModulePolicyGraphVertexLabel::numerical_values)
                            .def_ro("memory_state", &ModulePolicyGraphVertexLabel::memory_state);
    urd::python::add_comparison(vertex_label);

    {
        auto graph = nb::class_<ModulePolicyGraph>(m, "ModulePolicyGraph");
        urd::python::bind_graph(graph);
        vefr::python::bind_algorithms(graph, vefr::python::one_color, urd::vertex_data, urd::edge_data);
    }

    nb::class_<SccStructuralTerminationResult>(m, "SccStructuralTerminationResult")
        .def_ro("booleans", &SccStructuralTerminationResult::booleans)
        .def_ro("numericals", &SccStructuralTerminationResult::numericals);

    nb::class_<ModuleSieveStructuralTerminationResult>(m, "ModuleSieveStructuralTerminationResult")
        .def_ro("scc_results", &ModuleSieveStructuralTerminationResult::scc_results)
        .def_ro("counterexample", &ModuleSieveStructuralTerminationResult::counterexample, nb::keep_alive<0, 1>())
        .def_ro("surviving_rules", &ModuleSieveStructuralTerminationResult::surviving_rules)
        .def("is_terminating", &ModuleSieveStructuralTerminationResult::is_terminating);

    nb::class_<ModuleStructuralTerminationResult>(m, "ModuleStructuralTerminationResult")
        .def_ro("status", &ModuleStructuralTerminationResult::status)
        .def_ro("incomplete_result", &ModuleStructuralTerminationResult::incomplete_result, nb::keep_alive<0, 1>())
        .def_ro("sieve_result", &ModuleStructuralTerminationResult::sieve_result, nb::keep_alive<0, 1>())
        .def("is_terminating", &ModuleStructuralTerminationResult::is_terminating);

    nb::class_<ProgramStructuralTerminationResult>(m, "ProgramStructuralTerminationResult")
        .def_ro("status", &ProgramStructuralTerminationResult::status)
        .def_ro("module_results", &ProgramStructuralTerminationResult::module_results)
        .def_ro("recursive_call_rules", &ProgramStructuralTerminationResult::recursive_call_rules)
        .def("is_terminating", &ProgramStructuralTerminationResult::is_terminating);

    m.def("structural_termination",
          nb::overload_cast<ModuleView, std::size_t, bool, bool>(&structural_termination),
          "module"_a,
          "max_features"_a = runir::kr::ps::dl::default_max_features,
          "use_incomplete_preprocessing"_a = runir::kr::ps::dl::default_use_incomplete_preprocessing,
          "use_memory_scc_scope"_a = runir::kr::ps::dl::default_use_memory_scc_scope,
          nb::keep_alive<0, 1>(),
          "Decide structural termination with configurable feature limit and optional memory-SCC-scoped incomplete preprocessing. For Action rules, concrete "
          "forward termination assumes every selected applicable tuple satisfies the declared effects; runtime checks only visited transitions.");

    m.def("structural_termination",
          nb::overload_cast<ProgramView, std::size_t, bool, bool>(&structural_termination),
          "program"_a,
          "max_features"_a = runir::kr::ps::dl::default_max_features,
          "use_incomplete_preprocessing"_a = runir::kr::ps::dl::default_use_incomplete_preprocessing,
          "use_memory_scc_scope"_a = runir::kr::ps::dl::default_use_memory_scc_scope,
          nb::keep_alive<0, 1>(),
          "Conservatively decide structural termination of a module program, including inter-module call graph cycles. Concrete Action-rule termination "
          "assumes every selected tuple is applicable.");

    m.def("incomplete_structural_termination",
          nb::overload_cast<ModuleView, bool>(&incomplete_structural_termination),
          "module"_a,
          "use_memory_scc_scope"_a = runir::kr::ps::dl::default_use_memory_scc_scope,
          nb::keep_alive<0, 1>(),
          "Apply the incomplete termination proof within residual memory SCCs by default, assuming Action-rule effects cover every selected applicable tuple.");

    m.def("incomplete_structural_termination",
          nb::overload_cast<ProgramView, bool>(&incomplete_structural_termination),
          "program"_a,
          "use_memory_scc_scope"_a = runir::kr::ps::dl::default_use_memory_scc_scope,
          nb::keep_alive<0, 1>(),
          "Apply the incomplete proof to every module using residual memory SCCs by default and reject recursive or unresolved calls. Action rules assume "
          "every selected tuple is applicable.");
}

}  // namespace runir::kr::ps::ext::dl
