// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/dl/syntax/grammar/constructor_repository.hpp>
#include <runir/kr/dl/syntax/grammar/formatter.hpp>
#include <runir/kr/dl/syntax/grammar/non_terminal_view.hpp>
#include <urd/python/bindings.hpp>

namespace runir::kr::dl
{

void bind_grammar_non_terminal(nb::module_& m)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, grammar::NonTerminalTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, grammar::ConstructorRepository>(m); });
}

}  // namespace runir::kr::dl
