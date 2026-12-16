// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/kr/policy/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/list.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/syntax/rule_data.hpp>
#include <runir/kr/policy/syntax/reset_pair_builder.hpp>
#include <runir/kr/policy/syntax/reset_pair_view.hpp>
#include <runir/kr/policy/syntax/rule_view.hpp>
#include <runir/kr/policy/syntax/xcondition_view.hpp>
#include <runir/kr/policy/syntax/xeffect_view.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::policy
{

void bind_rule(nb::module_& m, RepositoryBinding& repository)
{
    nb::enum_<OrderDirection>(m, "OrderDirection").value("MIN", OrderDirection::MIN).value("MAX", OrderDirection::MAX);
    urd::python::bind_record<OrderTerm, Repository>(m);
    ygg::bind_insert<OrderTerm>(repository);

    // A concept rule's membership tests and changes, and a module's reset pairs (docs/concept-policies.rst).
    nb::enum_<ConditionOperation>(m, "ConditionOperation").value("BELONGS", ConditionOperation::BELONGS).value("NOT_BELONGS", ConditionOperation::NOT_BELONGS);
    nb::enum_<EffectOperation>(m, "EffectOperation").value("ENTER", EffectOperation::ENTER).value("EXIT", EffectOperation::EXIT);
    ygg::bind_unsigned_integer<ArgumentPosition>(m, "ArgumentPosition");
    urd::python::bind_data<ResetPair>(m);
    urd::python::bind_builder<ResetPair, Repository>(m);
    urd::python::bind_view<ResetPairView>(m);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, IndexicalTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, Repository>(m);
            ygg::bind_insert<T>(repository);
        });

    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, ConcreteRuleTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::policy
