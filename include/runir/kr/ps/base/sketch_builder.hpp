// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_SKETCH_BUILDER_HPP_
#define RUNIR_KR_PS_BASE_SKETCH_BUILDER_HPP_

#include "runir/kr/ps/base/sketch_data.hpp"
#include "runir/kr/ps/base/sketch_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace urd
{

/// The builder of Sketch: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::base::Sketch, C>
{
    urd::key<runir::kr::ps::base::Sketch> index;
    urd::Store<urd::sequence<urd::child<runir::kr::ps::Feature<runir::kr::BaseFamilyTag, runir::kr::dl::BooleanTag>, C>>> boolean_features;
    urd::Store<urd::sequence<urd::child<runir::kr::ps::Feature<runir::kr::BaseFamilyTag, runir::kr::dl::NumericalTag>, C>>> numerical_features;
    urd::Store<urd::sequence<urd::child<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>, C>>> rules;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"boolean_features", &builder::boolean_features>,
                           urd::field<"numerical_features", &builder::numerical_features>,
                           urd::field<"rules", &builder::rules>> {};
    }
};

}  // namespace urd

#endif
