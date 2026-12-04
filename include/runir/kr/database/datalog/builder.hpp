// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATABASE_DATALOG_BUILDER_HPP_
#define RUNIR_KR_DATABASE_DATALOG_BUILDER_HPP_

#include "runir/kr/database/datalog/data.hpp"
#include "runir/kr/database/datalog/view.hpp"

#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>

namespace urd
{
/// The builder of Relation: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Relation, C>
{
    urd::key<runir::kr::database::datalog::Relation> index;
    size_t id = 0;
    size_t arity = 0;
    bool input = false;
    size_t input_slot = 0;
    urd::flat_string name;
    bool weighted = false;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"id", &builder::id>,
                           urd::field<"arity", &builder::arity>,
                           urd::field<"input", &builder::input>,
                           urd::field<"input_slot", &builder::input_slot>,
                           urd::field<"name", &builder::name>,
                           urd::field<"weighted", &builder::weighted>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Atom: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Atom, C>
{
    urd::key<runir::kr::database::datalog::Atom> index;
    urd::child<runir::kr::database::datalog::Relation, C> relation;
    std::vector<runir::kr::database::datalog::Term> terms;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"relation", &builder::relation>, urd::field<"terms", &builder::terms>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Aggregate: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Aggregate, C>
{
    urd::key<runir::kr::database::datalog::Aggregate> index;
    runir::kr::database::datalog::AggregateFunction function = runir::kr::database::datalog::AggregateFunction::COUNT;
    ygg::uint_t result = 0;
    ygg::uint_t value = 0;
    std::vector<urd::child<runir::kr::database::datalog::Atom, C>> atoms;
    std::vector<urd::child<runir::kr::database::datalog::Atom, C>> negated;
    std::vector<runir::kr::database::datalog::Comparison> comparisons;
    std::vector<runir::kr::database::datalog::Arithmetic> arithmetic;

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

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Rule: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Rule, C>
{
    urd::key<runir::kr::database::datalog::Rule> index;
    urd::child<runir::kr::database::datalog::Atom, C> head;
    std::vector<urd::child<runir::kr::database::datalog::Atom, C>> atoms;
    std::vector<urd::child<runir::kr::database::datalog::Atom, C>> negated;
    std::vector<runir::kr::database::datalog::Comparison> comparisons;
    std::vector<urd::child<runir::kr::database::datalog::Aggregate, C>> aggregates;
    std::vector<runir::kr::database::datalog::Arithmetic> arithmetic;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"head", &builder::head>,
                           urd::field<"atoms", &builder::atoms>,
                           urd::field<"negated", &builder::negated>,
                           urd::field<"comparisons", &builder::comparisons>,
                           urd::field<"aggregates", &builder::aggregates>,
                           urd::field<"arithmetic", &builder::arithmetic>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Program: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::database::datalog::Program, C>
{
    urd::key<runir::kr::database::datalog::Program> index;
    std::vector<urd::child<runir::kr::database::datalog::Rule, C>> rules;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"rules", &builder::rules>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

}  // namespace urd

#endif
