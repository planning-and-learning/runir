// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/kr/description_logic/grammar/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/string.h>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/grammar/formatter.hpp>
#include <runir/kr/description_logic/syntax/grammar/grammar_view.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/formatting/formatter.hpp>

namespace runir::kr::description_logic
{

void bind_grammar_grammar(nb::module_& m)
{
    using Repository = runir::kr::description_logic::grammar::Repository;
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, boost::mp11::mp_append<grammar::DerivationRuleTypes, grammar::GrammarTypes>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, Repository>(m); });
}

}  // namespace runir::kr::description_logic
