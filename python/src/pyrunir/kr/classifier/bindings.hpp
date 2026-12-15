// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_CLASSIFIER_BINDINGS_HPP_
#define PYRUNIR_KR_CLASSIFIER_BINDINGS_HPP_

#include "module.hpp"

#include <runir/kr/classifier/declarations.hpp>

namespace runir::kr::classifier
{

void bind_classifier_literal(nb::module_& m);
void bind_classifier_clause(nb::module_& m);
void bind_classifier(nb::module_& m);
void bind_parser(nb::module_& m);
void bind_classifier_factory(nb::module_& m);

}  // namespace runir::kr::classifier

#endif
