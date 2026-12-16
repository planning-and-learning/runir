// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <memory>
#include <nanobind/stl/shared_ptr.h>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>

namespace runir::kr::description_logic
{

void bind_grammar_repository(nb::module_& m)
{
    auto repository = nb::class_<runir::kr::description_logic::grammar::Repository>(m, "Repository");
    repository.def("clear", &runir::kr::description_logic::grammar::Repository::clear).def("layer", &runir::kr::description_logic::grammar::Repository::layer);

    repository.def(nb::new_([](const tyr::formalism::PlanningDomain& planning_domain)
                            { return std::make_shared<runir::kr::description_logic::grammar::Repository>(planning_domain.repository()); }),
                   nb::arg("planning_domain"));
}

}  // namespace runir::kr::description_logic
