// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <runir/kr/description_logic/syntax/cnf_grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/cnf_grammar/translate.hpp>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>

namespace runir::kr::description_logic
{

void bind_cnf_grammar_translate(nb::module_& m)
{
    using TranslateFn =
        runir::kr::description_logic::cnf_grammar::GrammarView (*)(const runir::kr::description_logic::grammar::GrammarView&, runir::kr::description_logic::cnf_grammar::Repository&);

    m.def("translate", static_cast<TranslateFn>(&runir::kr::description_logic::cnf_grammar::translate), nb::arg("grammar"), nb::arg("repository"), nb::keep_alive<0, 2>());
}

}  // namespace runir::kr::description_logic
