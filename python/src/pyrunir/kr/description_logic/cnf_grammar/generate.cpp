// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/chrono.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/description_logic/syntax/cnf_grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/cnf_grammar/generate.hpp>
#include <runir/kr/description_logic/syntax/datas.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <tyr/planning/states/state_repository.hpp>

namespace runir::kr::description_logic
{

void bind_cnf_grammar_generate(nb::module_& m)
{
    nb::class_<runir::kr::description_logic::cnf_grammar::GenerateStatistics>(m, "GenerateStatistics")
        .def_ro("num_generated", &runir::kr::description_logic::cnf_grammar::GenerateStatistics::num_generated)
        .def_ro("num_pruned", &runir::kr::description_logic::cnf_grammar::GenerateStatistics::num_pruned)
        .def_ro("num_kept", &runir::kr::description_logic::cnf_grammar::GenerateStatistics::num_kept)
        .def_ro("total_time", &runir::kr::description_logic::cnf_grammar::GenerateStatistics::total_time);

    nb::class_<runir::kr::description_logic::cnf_grammar::GenerateOptions>(m, "GenerateOptions")
        .def(nb::init<>())
        .def_rw("max_syntactic_complexity", &runir::kr::description_logic::cnf_grammar::GenerateOptions::max_syntactic_complexity)
        .def_rw("max_time", &runir::kr::description_logic::cnf_grammar::GenerateOptions::max_time);

    nb::enum_<runir::kr::description_logic::cnf_grammar::GenerateStatus>(m, "GenerateStatus")
        .value("COMPLETED", runir::kr::description_logic::cnf_grammar::GenerateStatus::COMPLETED)
        .value("OUT_OF_TIME", runir::kr::description_logic::cnf_grammar::GenerateStatus::OUT_OF_TIME);

    nb::class_<runir::kr::description_logic::cnf_grammar::GenerateResultsFor>(m, "GenerateResults")
        .def_ro("statistics", &runir::kr::description_logic::cnf_grammar::GenerateResultsFor::statistics)
        .def_ro("status", &runir::kr::description_logic::cnf_grammar::GenerateResultsFor::status)
        .def_ro("concepts", &runir::kr::description_logic::cnf_grammar::GenerateResultsFor::concepts)
        .def_ro("roles", &runir::kr::description_logic::cnf_grammar::GenerateResultsFor::roles);

    m.def("generate_ground",
          &runir::kr::description_logic::cnf_grammar::generate<tyr::GroundTag>,
          nb::arg("grammar"),
          nb::arg("states"),
          nb::arg("output_repository"),
          nb::arg("denotation_repository"),
          nb::arg("options"),
          nb::keep_alive<0, 3>());
    m.def("generate_lifted",
          &runir::kr::description_logic::cnf_grammar::generate<tyr::LiftedTag>,
          nb::arg("grammar"),
          nb::arg("states"),
          nb::arg("output_repository"),
          nb::arg("denotation_repository"),
          nb::arg("options"),
          nb::keep_alive<0, 3>());
}

}  // namespace runir::kr::description_logic
