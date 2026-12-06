// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_SKETCH_DATA_HPP_
#define RUNIR_KR_PS_BASE_SKETCH_DATA_HPP_

#include "runir/kr/ps/base/declarations.hpp"
#include "runir/kr/ps/declarations.hpp"
#include "runir/kr/ps/dl/declarations.hpp"

#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace urd
{

template<>
struct data<runir::kr::ps::base::Sketch>
{
    urd::key<runir::kr::ps::base::Sketch> index;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::BaseFamilyTag, runir::kr::dl::BooleanTag>>>, urd::flat> boolean_features;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::BaseFamilyTag, runir::kr::dl::NumericalTag>>>, urd::flat> numerical_features;
    urd::Store<urd::sequence<urd::index<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>>>, urd::flat> rules;

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::BaseFamilyTag, runir::kr::dl::BooleanTag>>>, urd::flat> boolean_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::ps::Feature<runir::kr::BaseFamilyTag, runir::kr::dl::NumericalTag>>>, urd::flat> numerical_features_,
         urd::Store<urd::sequence<urd::index<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>>>, urd::flat> rules_) :
        index(),
        boolean_features(std::move(boolean_features_)),
        numerical_features(std::move(numerical_features_)),
        rules(std::move(rules_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"boolean_features", &data::boolean_features>,
                           urd::field<"numerical_features", &data::numerical_features>,
                           urd::field<"rules", &data::rules>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::ps::base::Sketch> key() const noexcept { return urd::key<runir::kr::ps::base::Sketch>(index); }
};

}  // namespace urd

#endif
