// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_AGGREGATE_BUILDER_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_AGGREGATE_BUILDER_HPP_

#include "runir/kr/datalog/syntax/aggregate_data.hpp"
#include "runir/kr/datalog/syntax/aggregate_view.hpp"
#include "runir/kr/datalog/syntax/atom_builder.hpp"

#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace urd
{

/// The builder of Aggregate: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::datalog::Aggregate, C>
{
    urd::key<runir::kr::datalog::Aggregate> index;
    runir::kr::datalog::AggregateFunction function {};
    ygg::uint_t result {};
    ygg::uint_t value {};
    urd::Store<urd::sequence<urd::child<runir::kr::datalog::Atom, C>>> atoms;
    urd::Store<urd::sequence<urd::child<runir::kr::datalog::Atom, C>>> negated;
    urd::Store<urd::sequence<runir::kr::datalog::Comparison>> comparisons;
    urd::Store<urd::sequence<runir::kr::datalog::Arithmetic>> arithmetic;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"function", &builder::function>,
                           urd::field<"result", &builder::result>,
                           urd::field<"value", &builder::value>,
                           urd::field<"atoms", &builder::atoms>,
                           urd::field<"negated", &builder::negated>,
                           urd::field<"comparisons", &builder::comparisons>,
                           urd::field<"arithmetic", &builder::arithmetic>> {};
    }
};

}  // namespace urd

#endif
