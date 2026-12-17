// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/kr/classifier/conversions.hpp"
#include "pyrunir/module.hpp"
#include "runir/kr/classifier/declarations.hpp"

#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/classifier/syntax/classifier_view.hpp>
#include <runir/kr/classifier/syntax/classifier_view.hpp>
#include <runir/kr/classifier/syntax/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::classifier
{

void bind_classifier_literal(nb::module_& m) { urd::python::bind_record<runir::kr::classifier::ClassifierLiteral, runir::kr::classifier::Repository>(m); }

}  // namespace runir::kr::classifier
