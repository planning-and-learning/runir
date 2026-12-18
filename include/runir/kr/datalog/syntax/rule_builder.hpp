// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_RULE_BUILDER_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_RULE_BUILDER_HPP_

#include "runir/kr/datalog/syntax/aggregate_builder.hpp"
#include "runir/kr/datalog/syntax/atom_builder.hpp"
#include "runir/kr/datalog/syntax/rule_data.hpp"
#include "runir/kr/datalog/syntax/rule_view.hpp"

#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace urd
{

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::datalog::Rule, C>
{
    urd::key<runir::kr::datalog::Rule> index;
    urd::child<runir::kr::datalog::Atom, C> head;
    urd::Store<urd::sequence<urd::child<runir::kr::datalog::Atom, C>>> atoms;
    urd::Store<urd::sequence<urd::child<runir::kr::datalog::Atom, C>>> negated;
    urd::Store<urd::sequence<runir::kr::datalog::Comparison>> comparisons;
    urd::Store<urd::sequence<urd::child<runir::kr::datalog::Aggregate, C>>> aggregates;
    urd::Store<urd::sequence<runir::kr::datalog::Arithmetic>> arithmetic;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"head", &builder::head>,
                           urd::field<"atoms", &builder::atoms>,
                           urd::field<"negated", &builder::negated>,
                           urd::field<"comparisons", &builder::comparisons>,
                           urd::field<"aggregates", &builder::aggregates>,
                           urd::field<"arithmetic", &builder::arithmetic>> {};
    }
};

}  // namespace urd

#endif
