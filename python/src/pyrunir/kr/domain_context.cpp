// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/shared_ptr.h>
#include <runir/kr/domain_context.hpp>
#include <runir/kr/ps/base/repository.hpp>
#include <runir/kr/ps/ext/repository.hpp>
#include <runir/kr/ps/icp/repository.hpp>
#include <runir/kr/uns/repository.hpp>
#include <tyr/formalism/planning/planning_domain.hpp>

namespace runir::kr
{

void bind_domain_context(nb::module_& m)
{
    using namespace nb::literals;
    nb::class_<DomainContext>(m, "DomainContext")
        .def(nb::new_(&DomainContext::create), "planning_domain"_a)
        .def_prop_ro(
            "base_repository",
            [](DomainContext& self) -> auto& { return *self.base_repository; },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "ext_repository",
            [](DomainContext& self) -> auto& { return *self.ext_repository; },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "icp_repository",
            [](DomainContext& self) -> auto& { return *self.icp_repository; },
            nb::rv_policy::reference_internal)
        .def_prop_ro("uns_repository", [](DomainContext& self) -> auto& { return *self.uns_repository; }, nb::rv_policy::reference_internal);
}

}  // namespace runir::kr
