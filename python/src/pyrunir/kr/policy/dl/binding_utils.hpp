// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_POLICY_DL_BINDING_UTILS_HPP_
#define PYRUNIR_KR_POLICY_DL_BINDING_UTILS_HPP_

#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/kr/policy/dl/optimization_bindings.hpp"
#include "pyrunir/kr/policy/conversions.hpp"
#include "pyrunir/module.hpp"

#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/evaluation_storage.hpp>
#include <runir/kr/dl/semantics/register_values_view.hpp>
#include <runir/kr/policy/dl/declarations.hpp>
#include <runir/kr/policy/dl/effect_data.hpp>
#include <runir/kr/policy/dl/evaluation.hpp>
#include <runir/kr/policy/evaluation.hpp>
#include <runir/kr/policy/declarations.hpp>
#include <runir/kr/policy/feature_data.hpp>
#include <runir/kr/policy/formatter.hpp>
#include <runir/kr/policy/syntactic_complexity.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <urd/python/bindings.hpp>
#include <vector>
#include <yggdrasil/python/bindings.hpp>

namespace runir::kr::python
{

namespace nb = nanobind;

/// The feature of FeatureTag and its concrete (DL) feature (bind_record), their insertion, the feature's expression, and optimize and the query
/// statistics of a feature.
template<runir::kr::policy::dl::FeatureTag FeatureTag, typename Repository>
void bind_feature_views(nb::module_& m, nb::class_<Repository>& repository)
{
    using FeatureView = urd::index_view<runir::kr::policy::Feature<FeatureTag>, Repository>;

    urd::python::bind_record<runir::kr::policy::Feature<FeatureTag>, Repository>(m);
    urd::python::bind_record<runir::kr::policy::ConcreteFeature<FeatureTag>, Repository>(m);
    bind_ps_optimize<Repository, FeatureView>(m);
    ygg::bind_insert<runir::kr::policy::Feature<FeatureTag>>(repository);
    ygg::bind_insert<runir::kr::policy::ConcreteFeature<FeatureTag>>(repository);
}

}  // namespace runir::kr::python

#endif
