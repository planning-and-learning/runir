// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_DECLARATIONS_HPP_
#define RUNIR_KR_DATALOG_DECLARATIONS_HPP_

#include "runir/kr/relational/declarations.hpp"
#include "yggdrasil/core/config.hpp"
#include "yggdrasil/formalism/declarations.hpp"
#include "yggdrasil/formalism/free_relations.hpp"
#include "yggdrasil/formalism/values.hpp"

#include <boost/mp11.hpp>
#include <compare>
#include <cstdint>
#include <limits>
#include <string_view>
#include <tuple>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/index.hpp>
#include <urd/elements/out_of_line.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

/// Stratified Datalog over relations of object columns, with aggregates, evaluated by evaluator.hpp.
namespace runir::kr::datalog
{
/// An input relation (an input slot of the evaluator) or a derived relation (the heads of rules).
struct RelationSymbol
{
    static constexpr std::string_view name = "DatalogRelationSymbol";
    using storage = urd::interned;
};

/// A relation applied to terms.
struct Atom
{
    static constexpr std::string_view name = "DatalogAtom";
    using storage = urd::interned;
};

/// `result = function value : body`, grouped by the body's variables that the enclosing rule's atoms bind.
struct Aggregate
{
    static constexpr std::string_view name = "DatalogAggregate";
    using storage = urd::interned;
};

/// head ← atoms, not negated, comparisons, aggregates.
struct Rule
{
    static constexpr std::string_view name = "DatalogRule";
    using storage = urd::interned;
};

struct Program
{
    static constexpr std::string_view name = "DatalogProgram";
    using storage = urd::interned;
};

namespace inputs
{
/// An input: the relation feature whose rows an input slot of a program reads (a Feature<Relation> of the features
/// repository, by index).
struct Input
{
    static constexpr std::string_view name = "DatalogInput";
    using storage = urd::interned;
};
}

using RepositoryTypes = boost::mp11::mp_list<RelationSymbol, Atom, Aggregate, Rule, Program, inputs::Input>;

class Repository;

enum class AggregateFunction : uint8_t
{
    /// The number of rows; 0 for a group without rows.
    COUNT,
    /// The sum of a column; 0 for a group without rows.
    SUM,
    /// The least value of a column; a group without rows has none.
    MIN,
    /// The greatest value of a column; a group without rows has none.
    MAX,
};

/// A variable, numbered within its rule, or an object constant.
struct Term
{
    enum class Kind : uint8_t
    {
        VARIABLE,
        CONSTANT,
    };
    Kind kind = Kind::VARIABLE;
    ygg::uint_t value = 0;

    static constexpr Term variable(ygg::uint_t variable) noexcept { return { Kind::VARIABLE, variable }; }

    static constexpr Term constant(ygg::uint_t object) noexcept { return { Kind::CONSTANT, object }; }

    [[nodiscard]] constexpr bool is_variable() const noexcept { return kind == Kind::VARIABLE; }

    friend constexpr bool operator==(const Term&, const Term&) = default;

    friend constexpr auto operator<=>(const Term& lhs, const Term& rhs) { return std::tie(lhs.kind, lhs.value) <=> std::tie(rhs.kind, rhs.value); }

    static constexpr auto cista_members() noexcept { return urd::Members<&Term::kind, &Term::value> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&Term::kind, &Term::value> {}; }
};

/// Values are ordered as uint_t; the largest value stands for infinity (see Arithmetic).
struct Comparison
{
    enum class Kind : uint8_t
    {
        EQUAL,
        NOT_EQUAL,
        LESS,
        LESS_EQUAL,
    };
    Kind kind = Kind::EQUAL;
    Term lhs;
    Term rhs;

    [[nodiscard]] constexpr bool holds(ygg::uint_t lhs_value, ygg::uint_t rhs_value) const noexcept
    {
        switch (kind)
        {
            case Kind::EQUAL:
                return lhs_value == rhs_value;
            case Kind::NOT_EQUAL:
                return lhs_value != rhs_value;
            case Kind::LESS:
                return lhs_value < rhs_value;
            case Kind::LESS_EQUAL:
                return lhs_value <= rhs_value;
        }
        return false;
    }

    friend constexpr bool operator==(const Comparison&, const Comparison&) = default;

    static constexpr auto cista_members() noexcept { return urd::Members<&Comparison::kind, &Comparison::lhs, &Comparison::rhs> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&Comparison::kind, &Comparison::lhs, &Comparison::rhs> {}; }
};

/// `result = lhs operation rhs`, binding the variable `result`. Values are {0, ..., M - 1} and infinity, M = the largest
/// uint_t: addition and multiplication saturate to infinity, subtraction at 0 (infinity minus anything is infinity), and
/// division by 0 is infinity; these are the numerical semantics of runir's description logics.
struct Arithmetic
{
    enum class Operation : uint8_t
    {
        ADD,
        SUBTRACT,
        MULTIPLY,
        DIVIDE,
        MIN,
        MAX,
    };
    static constexpr ygg::uint_t infinity = std::numeric_limits<ygg::uint_t>::max();

    Operation operation = Operation::ADD;
    Term lhs;
    Term rhs;
    ygg::uint_t result = 0;

    [[nodiscard]] constexpr ygg::uint_t apply(ygg::uint_t a, ygg::uint_t b) const noexcept
    {
        switch (operation)
        {
            case Operation::ADD:
                return a == infinity || b == infinity || a >= infinity - b ? infinity : a + b;
            case Operation::SUBTRACT:
                return a == infinity ? infinity : (b >= a ? 0 : a - b);
            case Operation::MULTIPLY:
                if (a == 0 || b == 0)
                    return 0;
                return a == infinity || b == infinity || a >= infinity / b ? infinity : a * b;
            case Operation::DIVIDE:
                if (b == 0 || a == infinity)
                    return infinity;
                return b == infinity ? 0 : a / b;
            case Operation::MIN:
                return a < b ? a : b;
            case Operation::MAX:
                return a < b ? b : a;
        }
        return infinity;
    }

    friend constexpr bool operator==(const Arithmetic&, const Arithmetic&) = default;

    static constexpr auto cista_members() noexcept { return urd::Members<&Arithmetic::operation, &Arithmetic::lhs, &Arithmetic::rhs, &Arithmetic::result> {}; }

    static constexpr auto identifying_members() noexcept
    { return urd::Members<&Arithmetic::operation, &Arithmetic::lhs, &Arithmetic::rhs, &Arithmetic::result> {}; }
};
}  // namespace runir::kr::datalog

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/datalog/syntax/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::datalog::Repository>
{
    using kinds = runir::kr::datalog::RepositoryTypes;
};

#if YGG_ENABLE_FMT_FORMATTERS
/// COUNT, SUM, MIN or MAX.
template<>
struct fmt::formatter<runir::kr::datalog::AggregateFunction> : ygg::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::datalog::AggregateFunction function, fmt::format_context& ctx) const;
};

/// A variable as ?n, a constant as its value.
template<>
struct fmt::formatter<runir::kr::datalog::Term> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::datalog::Term& term, fmt::format_context& ctx) const;
};

/// lhs op rhs.
template<>
struct fmt::formatter<runir::kr::datalog::Comparison> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::datalog::Comparison& comparison, fmt::format_context& ctx) const;
};

/// ?result = lhs op rhs.
template<>
struct fmt::formatter<runir::kr::datalog::Arithmetic> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::datalog::Arithmetic& arithmetic, fmt::format_context& ctx) const;
};
#endif

#endif
