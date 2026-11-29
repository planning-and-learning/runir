// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DL_GRAMMAR_BINDINGS_HPP_
#define PYRUNIR_KR_DL_GRAMMAR_BINDINGS_HPP_

#include "module.hpp"

namespace runir::kr::dl
{

void bind_grammar_records(nb::module_& m);
void bind_grammar_non_terminal(nb::module_& m);
void bind_grammar_grammar(nb::module_& m);
void bind_grammar_constructor_repository(nb::module_& m);
void bind_grammar_factory(nb::module_& m);
void bind_grammar_parser(nb::module_& m);

}  // namespace runir::kr::dl

#endif
