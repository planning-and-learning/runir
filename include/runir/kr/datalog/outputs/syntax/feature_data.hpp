// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_OUTPUTS_SYNTAX_FEATURE_DATA_HPP_
#define RUNIR_KR_DATALOG_OUTPUTS_SYNTAX_FEATURE_DATA_HPP_

#include "runir/kr/datalog/outputs/declarations.hpp"

#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace urd
{

/// A Datalog program over the repository's Repository whose input slot s reads the input inputs[s] (a datalog::inputs::Input), and whose
/// outputs are the heads that features read (only these are evaluated); static slots hold the same rows in every state.
template<>
struct data<runir::kr::datalog::outputs::Program>
{
    urd::key<runir::kr::datalog::outputs::Program> index;
    ygg::uint_t program {};
    urd::Store<urd::sequence<ygg::uint_t>, urd::flat> inputs {};
    urd::Store<urd::sequence<ygg::uint_t>, urd::flat> outputs {};
    urd::Store<urd::sequence<ygg::uint_t>, urd::flat> static_slots {};

    data() = default;

    data(ygg::uint_t program_,
         urd::Store<urd::sequence<ygg::uint_t>, urd::flat> inputs_,
         urd::Store<urd::sequence<ygg::uint_t>, urd::flat> outputs_,
         urd::Store<urd::sequence<ygg::uint_t>, urd::flat> static_slots_) :
        index(),
        program(program_),
        inputs(std::move(inputs_)),
        outputs(std::move(outputs_)),
        static_slots(std::move(static_slots_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"program", &data::program>,
                           urd::field<"inputs", &data::inputs>,
                           urd::field<"outputs", &data::outputs>,
                           urd::field<"static_slots", &data::static_slots>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::datalog::outputs::Program> key() const noexcept { return urd::key<runir::kr::datalog::outputs::Program>(index); }
};

/// A Datalog feature: its program and the head it reads.
template<runir::kr::features::FeatureTag Category>
struct data<runir::kr::datalog::outputs::ConcreteFeature<Category>>
{
    urd::key<runir::kr::datalog::outputs::ConcreteFeature<Category>> index;
    urd::index<runir::kr::datalog::outputs::Program> program {};
    ygg::uint_t relation {};

    data() = default;

    data(urd::index<runir::kr::datalog::outputs::Program> program_, ygg::uint_t relation_) : index(), program(program_), relation(relation_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"program", &data::program>, urd::field<"relation", &data::relation>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::datalog::outputs::ConcreteFeature<Category>> key() const noexcept
    { return urd::key<runir::kr::datalog::outputs::ConcreteFeature<Category>>(index); }
};

}  // namespace urd

#endif
