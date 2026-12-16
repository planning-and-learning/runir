// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/string.h>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/grammar/parser.hpp>
#include <tyr/formalism/repository.hpp>

namespace runir::kr::description_logic
{

void bind_grammar_parser(nb::module_& m)
{ m.def("parse_grammar", &runir::kr::description_logic::grammar::parse_grammar, nb::arg("description"), nb::arg("domain"), nb::arg("repository"), nb::keep_alive<0, 3>()); }

}  // namespace runir::kr::description_logic
