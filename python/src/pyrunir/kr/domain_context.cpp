// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/shared_ptr.h>
#include <runir/kr/domain_context.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>

namespace runir::kr
{

void bind_domain_context(nb::module_& m)
{
    using namespace nb::literals;
    nb::class_<DomainContext>(m, "DomainContext")
        .def(nb::new_(&DomainContext::create), "planning_domain"_a)
        .def_ro("policy_repository", &DomainContext::policy_repository);
}

}  // namespace runir::kr
