// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/features/module.hpp"

#include <runir/kr/features/semantics/value_builder.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::features
{

void bind_values(nb::module_& m)
{
    // A relation call argument's or a history's value: a relation of the task's value repository (a pyyggdrasil
    // RelationRepository); registers and call arguments are its rows (pyyggdrasil RowSchema).
    urd::python::bind_index<RelationSlot>(m);
    nb::class_<ValueBuilder>(m, "ValueBuilder").def(nb::init<>());
}

}  // namespace runir::kr::features
