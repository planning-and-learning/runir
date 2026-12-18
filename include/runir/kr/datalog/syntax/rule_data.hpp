// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_RULE_DATA_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_RULE_DATA_HPP_

#include "runir/kr/datalog/declarations.hpp"

#include <cstddef>
#include <span>
#include <string_view>
#include <urd/elements/flat_containers.hpp>
#include <urd/elements/index.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace urd
{

template<>
struct data<runir::kr::datalog::Rule>
{
    urd::key<runir::kr::datalog::Rule> index;
    urd::index<runir::kr::datalog::Atom> head;
    urd::Store<urd::sequence<urd::index<runir::kr::datalog::Atom>>, urd::flat> atoms;
    urd::Store<urd::sequence<urd::index<runir::kr::datalog::Atom>>, urd::flat> negated;
    urd::Store<urd::sequence<runir::kr::datalog::Comparison>, urd::flat> comparisons;
    urd::Store<urd::sequence<urd::index<runir::kr::datalog::Aggregate>>, urd::flat> aggregates;
    /// In order, after the aggregates; each may read the variables bound before it.
    urd::Store<urd::sequence<runir::kr::datalog::Arithmetic>, urd::flat> arithmetic;

    data() = default;

    data(urd::index<runir::kr::datalog::Atom> head_,
         urd::Store<urd::sequence<urd::index<runir::kr::datalog::Atom>>, urd::flat> atoms_,
         urd::Store<urd::sequence<urd::index<runir::kr::datalog::Atom>>, urd::flat> negated_,
         urd::Store<urd::sequence<runir::kr::datalog::Comparison>, urd::flat> comparisons_,
         urd::Store<urd::sequence<urd::index<runir::kr::datalog::Aggregate>>, urd::flat> aggregates_,
         urd::Store<urd::sequence<runir::kr::datalog::Arithmetic>, urd::flat> arithmetic_) :
        head(head_),
        atoms(std::move(atoms_)),
        negated(std::move(negated_)),
        comparisons(std::move(comparisons_)),
        aggregates(std::move(aggregates_)),
        arithmetic(std::move(arithmetic_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"head", &data::head>,
                           urd::field<"atoms", &data::atoms>,
                           urd::field<"negated", &data::negated>,
                           urd::field<"comparisons", &data::comparisons>,
                           urd::field<"aggregates", &data::aggregates>,
                           urd::field<"arithmetic", &data::arithmetic>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::datalog::Rule> key() const noexcept { return urd::key<runir::kr::datalog::Rule>(index); }
};

}  // namespace urd

#endif
