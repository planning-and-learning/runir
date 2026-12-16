// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <concepts>
#include <cstddef>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/vector.h>
#include <optional>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_view.hpp>
#include <runir/kr/description_logic/inputs/syntax/input_view.hpp>
#include <runir/kr/description_logic/semantics/constructor_view.hpp>
#include <runir/kr/description_logic/semantics/denotation_view.hpp>
#include <runir/kr/description_logic/syntax/formatter.hpp>
#include <string>
#include <tyr/formalism/object_view.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/containers/bitset_span.hpp>
#include <urd/python/owner.hpp>
#include <vector>

namespace runir::kr::description_logic
{
void bind_semantics_denotation(nb::module_& m)
{
    // A concept's and a role's values as their records hold them (their values), bound before the records.
    boost::mp11::mp_for_each<boost::mp11::mp_list<ConceptTag, RoleTag>>(
        [&]<typename Category>(Category /*category*/)
        {
            using Words = semantics::DenotationWords<Category>;
            auto words = nb::class_<Words>(m, std::string(Words::name).c_str());
            urd::python::bind_fields(words);
        });
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, semantics::DenotationTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/) { urd::python::bind_record<T, semantics::DenotationRepository>(m); });
}

}  // namespace runir::kr::description_logic
