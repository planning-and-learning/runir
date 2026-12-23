// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_DECLARATIONS_HPP_
#define RUNIR_KR_RELATIONAL_DECLARATIONS_HPP_

#include "tyr/formalism/relational/declarations.hpp"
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

namespace tyr::formalism::relational::detail
{
}

namespace runir::kr::relational
{
/// The operations of the relational algebra, their plans and the functions that make these (projection, selections, joins, set operations) are tyr's.
using namespace tyr::formalism::relational;

namespace detail
{
/// The parts of tyr's operations (hashing a join's key, copying fields, preparing an output) that runir's own are written with.
using namespace tyr::formalism::relational::detail;
}

/// The prepared operations of runir's own (urd::data<Plan>, values: no Store holds them), each built from its inputs' columns by its make_ function.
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
static_assert(boost::mp11::mp_is_set<QueryConstructorTags>::value, "runir::kr::relational::QueryConstructorTags: each tag once");

/// Query tags grouped by the shape of their records.
using QueryJoinTags = boost::mp11::mp_list<QueryJoinTag, QuerySemijoinTag, QueryAntijoinTag>;  ///< left_operand, right_operand and a JoinPlan
static_assert(boost::mp11::mp_is_set<QueryJoinTags>::value, "runir::kr::relational::QueryJoinTags: each tag once");
using QuerySetTags = boost::mp11::mp_list<QueryUnionTag, QueryDifferenceTag>;  ///< left_operand, right_operand and a SetPlan
static_assert(boost::mp11::mp_is_set<QuerySetTags>::value, "runir::kr::relational::QuerySetTags: each tag once");
using QueryBinaryTags = boost::mp11::mp_append<QueryJoinTags, QuerySetTags>;  ///< left_operand and right_operand
static_assert(boost::mp11::mp_is_set<QueryBinaryTags>::value, "runir::kr::relational::QueryBinaryTags: each tag once");
using QueryUnaryTags = boost::mp11::mp_list<QueryProjectTag, QueryRenameTag, QuerySelectEqualTag, QuerySelectValueTag>;  ///< operand
static_assert(boost::mp11::mp_is_set<QueryUnaryTags>::value, "runir::kr::relational::QueryUnaryTags: each tag once");
/// The queries with a prepared plan.
using QueryPlannedTags =
    boost::mp11::mp_append<QueryJoinTags, QuerySetTags, boost::mp11::mp_list<QueryProjectTag, QuerySelectEqualTag, QuerySelectValueTag, QueryGenericJoinTag>>;
static_assert(boost::mp11::mp_is_set<QueryPlannedTags>::value, "runir::kr::relational::QueryPlannedTags: each tag once");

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
using RepositoryTypes = boost::mp11::mp_append<boost::mp11::mp_list<Query<>>, boost::mp11::mp_transform<Query, QueryConstructorTags>>;

class Repository;
template<typename Tag = void>
using QueryView = urd::index_view<Query<Tag>, Repository>;

}  // namespace runir::kr::relational

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/relational/syntax/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::relational::Repository>
{
    using kinds = runir::kr::relational::RepositoryTypes;
};

#endif
