// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/dl/syntax/cnf_grammar/constructor_repository.hpp>
#include <runir/kr/dl/syntax/cnf_grammar/formatter.hpp>
#include <runir/kr/dl/syntax/cnf_grammar/non_terminal_view.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::dl
{

void bind_cnf_grammar_non_terminal(nb::module_& m)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, cnf_grammar::NonTerminalTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, cnf_grammar::ConstructorRepository>(m); });
}

}  // namespace runir::kr::dl
