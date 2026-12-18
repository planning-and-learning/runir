// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"

#include "outputs/module.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/propositional/outputs/syntax/feature_view.hpp>
#include <runir/kr/propositional/syntax/repository.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::propositional
{

void bind_module_definitions(nb::module_& m)
{
    nb::enum_<LogicalOperatorKind>(m, "LogicalOperatorKind").value("And", LogicalOperatorKind::And).value("Or", LogicalOperatorKind::Or);
    nb::enum_<ComparisonOperatorKind>(m, "ComparisonOperatorKind").value("Eq", ComparisonOperatorKind::Eq).value("Ne", ComparisonOperatorKind::Ne);
    nb::class_<Repository>(m, "Repository", "The propositions: records of the propositional repository.").def("layer", &Repository::layer);
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, SyntaxTypes>>([&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
                                                                                               { urd::python::bind_record<T, Repository>(m); });

    auto outputs_module = m.def_submodule("outputs");
    outputs::bind_module_definitions(outputs_module);
}

}  // namespace runir::kr::propositional
