// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_DECLARATIONS_HPP_
#define RUNIR_KR_DATALOG_DECLARATIONS_HPP_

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

namespace runir::kr::datalog
{
/// The prepared operations (urd::data<Plan>, values: no Store holds them), each built from its inputs' columns by its
/// make_ function.
struct ProjectionPlan
{
    static constexpr std::string_view name = "ProjectionPlan";
};

struct JoinPlan
{
    static constexpr std::string_view name = "JoinPlan";
};

struct SetPlan
{
    static constexpr std::string_view name = "SetPlan";
};

struct SelectEqualPlan
{
    static constexpr std::string_view name = "SelectEqualPlan";
};

struct SelectValuePlan
{
    static constexpr std::string_view name = "SelectValuePlan";
};

struct GenericJoinPlan
{
    static constexpr std::string_view name = "GenericJoinPlan";
};

struct DistancePlan
{
    static constexpr std::string_view name = "DistancePlan";
};

/// The query operations. Each tag's name is its type's (urd::name: Query<QueryJoinTag> is QueryJoin); its operation,
/// the word a query plan is written with.
struct QueryInputTag
{
    static constexpr std::string_view name = "Input";
    static constexpr std::string_view operation = "input";
};

struct QueryEmptyTag
{
    static constexpr std::string_view name = "Empty";
    static constexpr std::string_view operation = "empty";
};

struct QueryJoinTag
{
    static constexpr std::string_view name = "Join";
    static constexpr std::string_view operation = "hash_join";
};

struct QueryProjectTag
{
    static constexpr std::string_view name = "Project";
    static constexpr std::string_view operation = "project";
};

struct QueryRenameTag
{
    static constexpr std::string_view name = "Rename";
    static constexpr std::string_view operation = "rename";
};

struct QuerySelectEqualTag
{
    static constexpr std::string_view name = "SelectEqual";
    static constexpr std::string_view operation = "select_equal";
};

struct QuerySelectValueTag
{
    static constexpr std::string_view name = "SelectValue";
    static constexpr std::string_view operation = "select_value";
};

struct QueryUnionTag
{
    static constexpr std::string_view name = "Union";
    static constexpr std::string_view operation = "union";
};

struct QueryDifferenceTag
{
    static constexpr std::string_view name = "Difference";
    static constexpr std::string_view operation = "difference";
};

struct QueryGenericJoinTag
{
    static constexpr std::string_view name = "GenericJoin";
    static constexpr std::string_view operation = "generic_join";
};

/// R ⋉ S: the rows of R with a match in S on their shared columns.
struct QuerySemijoinTag
{
    static constexpr std::string_view name = "Semijoin";
    static constexpr std::string_view operation = "semijoin";
};

/// R ▷ S: the rows of R without a match in S on their shared columns.
struct QueryAntijoinTag
{
    static constexpr std::string_view name = "Antijoin";
    static constexpr std::string_view operation = "antijoin";
};

using QueryConstructorTags = boost::mp11::mp_list<QueryInputTag,
                                                  QueryEmptyTag,
                                                  QueryJoinTag,
                                                  QueryProjectTag,
                                                  QueryRenameTag,
                                                  QuerySelectEqualTag,
                                                  QuerySelectValueTag,
                                                  QueryUnionTag,
                                                  QueryDifferenceTag,
                                                  QueryGenericJoinTag,
                                                  QuerySemijoinTag,
                                                  QueryAntijoinTag>;
static_assert(boost::mp11::mp_is_set<QueryConstructorTags>::value, "runir::kr::datalog::QueryConstructorTags: each tag once");

/// Query tags grouped by the shape of their records.
using QueryJoinTags = boost::mp11::mp_list<QueryJoinTag, QuerySemijoinTag, QueryAntijoinTag>;  ///< left_operand, right_operand and a JoinPlan
static_assert(boost::mp11::mp_is_set<QueryJoinTags>::value, "runir::kr::datalog::QueryJoinTags: each tag once");
using QuerySetTags = boost::mp11::mp_list<QueryUnionTag, QueryDifferenceTag>;  ///< left_operand, right_operand and a SetPlan
static_assert(boost::mp11::mp_is_set<QuerySetTags>::value, "runir::kr::datalog::QuerySetTags: each tag once");
using QueryBinaryTags = boost::mp11::mp_append<QueryJoinTags, QuerySetTags>;  ///< left_operand and right_operand
static_assert(boost::mp11::mp_is_set<QueryBinaryTags>::value, "runir::kr::datalog::QueryBinaryTags: each tag once");
using QueryUnaryTags = boost::mp11::mp_list<QueryProjectTag, QueryRenameTag, QuerySelectEqualTag, QuerySelectValueTag>;  ///< operand
static_assert(boost::mp11::mp_is_set<QueryUnaryTags>::value, "runir::kr::datalog::QueryUnaryTags: each tag once");
/// The queries with a prepared plan.
using QueryPlannedTags =
    boost::mp11::mp_append<QueryJoinTags, QuerySetTags, boost::mp11::mp_list<QueryProjectTag, QuerySelectEqualTag, QuerySelectValueTag, QueryGenericJoinTag>>;
static_assert(boost::mp11::mp_is_set<QueryPlannedTags>::value, "runir::kr::datalog::QueryPlannedTags: each tag once");

/// Tag void is the type-erased query holding one of the concrete query records.
template<typename Tag = void>
    requires(std::is_void_v<Tag> || boost::mp11::mp_set_contains<QueryConstructorTags, Tag>::value)
struct Query
{
    static constexpr std::string_view name = urd::joined_name<"Query", Tag::name>;
    using storage = urd::interned;
};

/// The query of any operation is named Query: its tag's argument, void, has no name.
template<>
struct Query<void>
{
    static constexpr std::string_view name = "Query";
    using storage = urd::interned;
};
class QueryPlan;
/// The erased query record followed by one concrete record per constructor tag.
using QuerySymbolTypes = boost::mp11::mp_append<boost::mp11::mp_list<Query<>>, boost::mp11::mp_transform<Query, QueryConstructorTags>>;

class QueryRepository;
template<typename Tag = void>
using QueryView = urd::index_view<Query<Tag>, QueryRepository>;

}  // namespace runir::kr::datalog

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/datalog/syntax/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::datalog::QueryRepository>
{
    using kinds = runir::kr::datalog::QuerySymbolTypes;
};

/// Stratified Datalog over relations of object columns, with aggregates, evaluated by evaluator.hpp.
namespace runir::kr::datalog
{
/// An input relation (an input slot of the evaluator) or a derived relation (the heads of rules).
struct Relation
{
    static constexpr std::string_view name = "DatalogRelation";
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

using ProgramSymbolTypes = boost::mp11::mp_list<Relation, Atom, Aggregate, Rule, Program>;

class ProgramRepository;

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
/// src/kr/datalog/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::datalog::ProgramRepository>
{
    using kinds = runir::kr::datalog::ProgramSymbolTypes;
};

#endif
