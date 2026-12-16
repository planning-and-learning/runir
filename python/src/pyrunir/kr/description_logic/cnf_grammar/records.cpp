// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "../module.hpp"
#include "bindings.hpp"
#include "pyrunir/kr/description_logic/cnf_grammar/conversions.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/description_logic/syntax/cnf_grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/cnf_grammar/formatter.hpp>
#include <runir/kr/description_logic/syntax/formatter.hpp>
#include <runir/kr/description_logic/syntax/record_view.hpp>
#include <runir/kr/description_logic/semantics/syntactic_complexity.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::description_logic
{

void bind_cnf_grammar_records(nb::module_& m)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<
        boost::mp11::mp_identity,
        boost::mp11::mp_append<cnf_grammar::ConceptTypes, cnf_grammar::RoleTypes>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, cnf_grammar::Repository>(m); });
}

}  // namespace runir::kr::description_logic
