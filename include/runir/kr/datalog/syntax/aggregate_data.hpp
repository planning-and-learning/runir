// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_AGGREGATE_DATA_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_AGGREGATE_DATA_HPP_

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
struct data<runir::kr::datalog::Aggregate>
{
    urd::key<runir::kr::datalog::Aggregate> index;
    runir::kr::datalog::AggregateFunction function = runir::kr::datalog::AggregateFunction::COUNT;
    /// The variable that receives the aggregate, fresh in the enclosing rule.
    ygg::uint_t result = 0;
    /// The aggregated variable of SUM, MIN and MAX; COUNT counts the body's distinct variable assignments.
    ygg::uint_t value = 0;
    urd::Store<urd::sequence<urd::index<runir::kr::datalog::Atom>>, urd::flat> atoms;
    urd::Store<urd::sequence<urd::index<runir::kr::datalog::Atom>>, urd::flat> negated;
    urd::Store<urd::sequence<runir::kr::datalog::Comparison>, urd::flat> comparisons;
    /// In order; each may read the atoms' variables and the earlier results.
    urd::Store<urd::sequence<runir::kr::datalog::Arithmetic>, urd::flat> arithmetic;

    data() = default;

    data(runir::kr::datalog::AggregateFunction function_,
         ygg::uint_t result_,
         ygg::uint_t value_,
         urd::Store<urd::sequence<urd::index<runir::kr::datalog::Atom>>, urd::flat> atoms_,
         urd::Store<urd::sequence<urd::index<runir::kr::datalog::Atom>>, urd::flat> negated_,
         urd::Store<urd::sequence<runir::kr::datalog::Comparison>, urd::flat> comparisons_,
         urd::Store<urd::sequence<runir::kr::datalog::Arithmetic>, urd::flat> arithmetic_) :
        function(function_),
        result(result_),
        value(value_),
        atoms(std::move(atoms_)),
        negated(std::move(negated_)),
        comparisons(std::move(comparisons_)),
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
        return urd::Fields<urd::field<"function", &data::function>,
                           urd::field<"result", &data::result>,
                           urd::field<"value", &data::value>,
                           urd::field<"atoms", &data::atoms>,
                           urd::field<"negated", &data::negated>,
                           urd::field<"comparisons", &data::comparisons>,
                           urd::field<"arithmetic", &data::arithmetic>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::datalog::Aggregate> key() const noexcept { return urd::key<runir::kr::datalog::Aggregate>(index); }
};

}  // namespace urd

#endif
