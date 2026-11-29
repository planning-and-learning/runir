// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <nanobind/stl/list.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/ps/icp/formatter.hpp>
#include <runir/kr/ps/icp/repository.hpp>
#include <runir/kr/ps/icp/rule_data.hpp>
#include <runir/kr/ps/icp/rule_view.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::ps::icp
{

void bind_rule(nb::module_& m, RepositoryBinding& repository)
{
    boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, ConcreteRuleTypes>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::ps::icp
