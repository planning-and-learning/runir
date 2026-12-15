// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "../module.hpp"
#include "bindings.hpp"
#include "pyrunir/kr/dl/cnf_grammar/conversions.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/dl/syntax/cnf_grammar/constructor_repository.hpp>
#include <runir/kr/dl/syntax/cnf_grammar/formatter.hpp>
#include <runir/kr/dl/syntax/formatter.hpp>
#include <runir/kr/dl/syntax/record_view.hpp>
#include <runir/kr/dl/semantics/syntactic_complexity.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::dl
{

void bind_cnf_grammar_records(nb::module_& m)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<
        boost::mp11::mp_identity,
        boost::mp11::mp_append<cnf_grammar::ConceptTypes, cnf_grammar::RoleTypes, cnf_grammar::BooleanTypes, cnf_grammar::NumericalTypes>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, cnf_grammar::ConstructorRepository>(m); });
}

}  // namespace runir::kr::dl
