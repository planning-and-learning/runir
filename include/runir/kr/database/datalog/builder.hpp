// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATABASE_DATALOG_BUILDER_HPP_
#define RUNIR_KR_DATABASE_DATALOG_BUILDER_HPP_

#include "runir/kr/database/datalog/data.hpp"
#include "runir/kr/database/datalog/view.hpp"

#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace urd
{
/// The builder of Relation: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Relation, C>
{
    urd::key<runir::kr::database::datalog::Relation> index;
    size_t id {};
    size_t arity {};
    bool input {};
    size_t input_slot {};
    urd::flat_string name;
    bool weighted {};

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"id", &builder::id>,
                           urd::field<"arity", &builder::arity>,
                           urd::field<"input", &builder::input>,
                           urd::field<"input_slot", &builder::input_slot>,
                           urd::field<"name", &builder::name>,
                           urd::field<"weighted", &builder::weighted>> {};
    }
};

/// The builder of Atom: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Atom, C>
{
    urd::key<runir::kr::database::datalog::Atom> index;
    urd::child<runir::kr::database::datalog::Relation, C> relation;
    urd::Store<urd::sequence<runir::kr::database::datalog::Term>> terms;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"relation", &builder::relation>, urd::field<"terms", &builder::terms>> {}; }
};

/// The builder of Aggregate: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Aggregate, C>
{
    urd::key<runir::kr::database::datalog::Aggregate> index;
    runir::kr::database::datalog::AggregateFunction function {};
    ygg::uint_t result {};
    ygg::uint_t value {};
    urd::Store<urd::sequence<urd::child<runir::kr::database::datalog::Atom, C>>> atoms;
    urd::Store<urd::sequence<urd::child<runir::kr::database::datalog::Atom, C>>> negated;
    urd::Store<urd::sequence<runir::kr::database::datalog::Comparison>> comparisons;
    urd::Store<urd::sequence<runir::kr::database::datalog::Arithmetic>> arithmetic;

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

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Rule, C>
{
    urd::key<runir::kr::database::datalog::Rule> index;
    urd::child<runir::kr::database::datalog::Atom, C> head;
    urd::Store<urd::sequence<urd::child<runir::kr::database::datalog::Atom, C>>> atoms;
    urd::Store<urd::sequence<urd::child<runir::kr::database::datalog::Atom, C>>> negated;
    urd::Store<urd::sequence<runir::kr::database::datalog::Comparison>> comparisons;
    urd::Store<urd::sequence<urd::child<runir::kr::database::datalog::Aggregate, C>>> aggregates;
    urd::Store<urd::sequence<runir::kr::database::datalog::Arithmetic>> arithmetic;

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

/// The builder of Program: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Program, C>
{
    urd::key<runir::kr::database::datalog::Program> index;
    urd::Store<urd::sequence<urd::child<runir::kr::database::datalog::Rule, C>>> rules;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"rules", &builder::rules>> {}; }
};

}  // namespace urd

#endif
