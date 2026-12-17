// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/string.h>
#include <runir/kr/classifier/syntax/classifier_factory.hpp>
#include <runir/kr/classifier/syntax/repository.hpp>

namespace runir::kr::classifier
{

void bind_classifier_factory(nb::module_& m)
{
    nb::class_<ClassifierFactory>(m, "ClassifierFactory")
        .def_static("create_empty", &ClassifierFactory::create_empty, nb::arg("repository"), nb::keep_alive<0, 1>())
        .def_static("create_empty_description", &ClassifierFactory::create_empty_description);
}

}  // namespace runir::kr::classifier
