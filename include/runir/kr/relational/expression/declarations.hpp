// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_DECLARATIONS_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <memory>
#include <string_view>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>
#include <urd/elements/view_decl.hpp>

/**
 * The relational expressions: queries over the atoms of a state or a goal and over the values of other features
 * (inputs), as a policy writes them (q_*). Each is interned in the expression repository, with the relational plan
 * of its operation (relational/semantics/plan_data.hpp) derived when it is interned.
 */

namespace runir::kr::relational::expression
{

/// A query column: its name, interned, so that the same name is the same column label.
struct QueryColumn
{
    using storage = urd::interned;
    static constexpr auto name = "QueryColumn";
};

template<typename Tag = void>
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

/// The atoms of a predicate in the state.
template<tyr::formalism::FactKind T>
struct AtomicStateTag
{
    static constexpr std::string_view name = urd::joined_name<"AtomicState", T::name>;
    static constexpr auto keyword = "q_atomic_state";
    using FactKind = T;
};

/// The atoms of a predicate in the goal, of a polarity.
template<tyr::formalism::FactKind T>
struct AtomicGoalTag
{
    static constexpr std::string_view name = urd::joined_name<"AtomicGoal", T::name>;
    static constexpr auto keyword = "q_atomic_goal";
    using FactKind = T;
};

template<typename T>
struct IsAtomicStateTag : std::false_type
{
};

template<tyr::formalism::FactKind T>
struct IsAtomicStateTag<AtomicStateTag<T>> : std::true_type
{
};

template<typename T>
inline constexpr bool is_atomic_state_tag_v = IsAtomicStateTag<T>::value;

template<typename T>
struct IsAtomicGoalTag : std::false_type
{
};

template<tyr::formalism::FactKind T>
struct IsAtomicGoalTag<AtomicGoalTag<T>> : std::true_type
{
};

template<typename T>
inline constexpr bool is_atomic_goal_tag_v = IsAtomicGoalTag<T>::value;

/**
 * Inputs: the leaves that read another feature's value: each names the feature by its index (InputIdentifier; feature()
 * views it over the features repository); it prints as that feature where the hub formats.
 */

/// A unary relation feature, in one column.
struct QueryConceptTag
{
    static constexpr auto name = "Concept";
    static constexpr auto keyword = "q_concept";
};

/// A binary relation feature, in two columns.
struct QueryRoleTag
{
    static constexpr auto name = "Role";
    static constexpr auto keyword = "q_role";
};

/// A Boolean feature as a nullary relation: its one row iff the Boolean holds.
struct QueryBooleanTag
{
    static constexpr auto name = "Boolean";
    static constexpr auto keyword = "q_boolean";
};

/// A numerical feature as a relation with one row, holding the value.
struct QueryNumericalTag
{
    static constexpr auto name = "Numerical";
    static constexpr auto keyword = "q_numerical";
};

using QueryInputTags = boost::mp11::mp_list<QueryConceptTag, QueryRoleTag, QueryBooleanTag, QueryNumericalTag>;

template<typename T>
concept QueryInputTag = boost::mp11::mp_contains<QueryInputTags, T>::value;

/// The feature category an input of Tag reads: a relation (q_concept, q_role), a Boolean or a numerical.
template<QueryInputTag Tag>
using InputCategory = std::conditional_t<std::same_as<Tag, QueryBooleanTag>,
                                         runir::kr::description_logic::BooleanTag,
                                         std::conditional_t<std::same_as<Tag, QueryNumericalTag>, runir::kr::description_logic::NumericalTag, runir::kr::features::RelationTag>>;

/// The feature an input of Tag reads (a Feature<C> of the features repository).
template<QueryInputTag Tag>
using InputFeature = runir::kr::features::Feature<InputCategory<Tag>>;

/// The identifier of an input of Tag: the index of the feature bound to it (features::InputIdentifier).
template<QueryInputTag Tag>
using InputIdentifier = runir::kr::features::InputIdentifier<InputCategory<Tag>>;

struct QueryJoinTag
{
    static constexpr auto name = "Join";
    static constexpr auto keyword = "q_join";
};

struct QueryProjectTag
{
    static constexpr auto name = "Project";
    static constexpr auto keyword = "q_project";
};

struct QueryRenameTag
{
    static constexpr auto name = "Rename";
    static constexpr auto keyword = "q_rename";
};

struct QuerySelectEqualTag
{
    static constexpr auto name = "SelectEqual";
    static constexpr auto keyword = "q_select_equal";
};

struct QuerySelectValueTag
{
    static constexpr auto name = "SelectValue";
    static constexpr auto keyword = "q_select_value";
};

struct QueryUnionTag
{
    static constexpr auto name = "Union";
    static constexpr auto keyword = "q_union";
};

struct QueryDifferenceTag
{
    static constexpr auto name = "Difference";
    static constexpr auto keyword = "q_difference";
};

struct QueryGenericJoinTag
{
    static constexpr auto name = "GenericJoin";
    static constexpr auto keyword = "q_generic_join";
};

struct QueryEmptyTag
{
    static constexpr auto name = "Empty";
    static constexpr auto keyword = "q_empty";
};

/// The surface syntax of a query's projection to a concept (c_project) or a role (r_project): a relational feature over
/// the projection, which a description logic expression reads through an input.
struct ProjectTag
{
};

struct ConceptProjectSyntaxTag
{
    static constexpr auto keyword = "c_project";
};

struct RoleProjectSyntaxTag
{
    static constexpr auto keyword = "r_project";
};

using QueryConstructorTags = boost::mp11::mp_list<AtomicStateTag<tyr::formalism::StaticTag>,
                                                  AtomicStateTag<tyr::formalism::FluentTag>,
                                                  AtomicStateTag<tyr::formalism::DerivedTag>,
                                                  AtomicGoalTag<tyr::formalism::StaticTag>,
                                                  AtomicGoalTag<tyr::formalism::FluentTag>,
                                                  AtomicGoalTag<tyr::formalism::DerivedTag>,
                                                  QueryConceptTag,
                                                  QueryRoleTag,
                                                  QueryBooleanTag,
                                                  QueryNumericalTag,
                                                  QueryJoinTag,
                                                  QueryProjectTag,
                                                  QueryRenameTag,
                                                  QuerySelectEqualTag,
                                                  QuerySelectValueTag,
                                                  QueryUnionTag,
                                                  QueryDifferenceTag,
                                                  QueryGenericJoinTag,
                                                  QueryEmptyTag>;
static_assert(boost::mp11::mp_is_set<QueryConstructorTags>::value, "runir::kr::relational::expression::QueryConstructorTags: each tag once");

/// The set operations: left_operand and right_operand of identical columns, and a SetPlan.
using QuerySetTags = boost::mp11::mp_list<QueryUnionTag, QueryDifferenceTag>;
static_assert(boost::mp11::mp_is_set<QuerySetTags>::value, "runir::kr::relational::expression::QuerySetTags: each tag once");

using QueryTypes = boost::mp11::mp_transform<Query, QueryConstructorTags>;

using RepositoryTypes = boost::mp11::mp_append<QueryTypes, boost::mp11::mp_list<Query<>, QueryColumn>>;

/// The repository of RepositoryTypes (relational/expression/syntax/repository.hpp), a class of its own.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

template<typename Tag = void>
using QueryView = urd::index_view<Query<Tag>, Repository>;

}  // namespace runir::kr::relational::expression

/// The expression repository's builders, of its kinds, are written (as are their views), compared and hashed out of
/// line, in src/kr/relational/expression/syntax/formatter.cpp (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::relational::expression::Repository>
{
    using kinds = runir::kr::relational::expression::RepositoryTypes;
};

#endif
