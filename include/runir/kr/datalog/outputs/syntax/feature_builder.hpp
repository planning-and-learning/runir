// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_DATALOG_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/datalog/outputs/syntax/feature_data.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"

#include <urd/elements/children.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace urd
{

/// The builder of a Datalog program: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::datalog::outputs::Program, C>
{
    urd::key<runir::kr::datalog::outputs::Program> index;
    ygg::uint_t program {};
    urd::Store<urd::sequence<ygg::uint_t>> inputs;
    urd::Store<urd::sequence<ygg::uint_t>> outputs;
    urd::Store<urd::sequence<ygg::uint_t>> static_slots;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"program", &builder::program>,
                           urd::field<"inputs", &builder::inputs>,
                           urd::field<"outputs", &builder::outputs>,
                           urd::field<"static_slots", &builder::static_slots>> {};
    }
};

/// The builder of a Datalog feature: its record's members, each the counterpart of its record's.
template<runir::kr::features::FeatureTag Category, typename C>
struct builder<runir::kr::datalog::outputs::ConcreteFeature<Category>, C>
{
    urd::key<runir::kr::datalog::outputs::ConcreteFeature<Category>> index;
    urd::child<runir::kr::datalog::outputs::Program, C> program;
    ygg::uint_t relation {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"program", &builder::program>, urd::field<"relation", &builder::relation>> {}; }
};

}  // namespace urd

#endif
