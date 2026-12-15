// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DECLARATIONS_HPP_
#define RUNIR_DECLARATIONS_HPP_

#include "runir/kr/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>
#include <urd/elements/view_decl.hpp>

namespace runir::kr::dl
{

/**
 * Categories
 */

struct ConceptTag
{
    static constexpr auto name = "Concept";
    static constexpr auto keyword = "concept";
};

struct RoleTag
{
    static constexpr auto name = "Role";
    static constexpr auto keyword = "role";
};

struct BooleanTag
{
    static constexpr auto name = "Boolean";
    static constexpr auto keyword = "boolean";
};

struct NumericalTag
{
    static constexpr auto name = "Numerical";
    static constexpr auto keyword = "numerical";
};

using CategoryTags = boost::mp11::mp_list<ConceptTag, RoleTag, BooleanTag, NumericalTag>;
static_assert(boost::mp11::mp_is_set<CategoryTags>::value, "runir::kr::dl::CategoryTags: each tag once");
using ConceptOrRoleTags = boost::mp11::mp_list<ConceptTag, RoleTag>;
static_assert(boost::mp11::mp_is_set<ConceptOrRoleTags>::value, "runir::kr::dl::ConceptOrRoleTags: each tag once");
using BooleanOrNumericalTags = boost::mp11::mp_list<BooleanTag, NumericalTag>;
static_assert(boost::mp11::mp_is_set<BooleanOrNumericalTags>::value, "runir::kr::dl::BooleanOrNumericalTags: each tag once");

template<typename T>
concept CategoryTag = boost::mp11::mp_set_contains<CategoryTags, T>::value;

template<typename T>
concept ConceptOrRoleTag = CategoryTag<T> && boost::mp11::mp_set_contains<ConceptOrRoleTags, T>::value;

template<typename T>
concept BooleanOrNumericalTag = CategoryTag<T> && boost::mp11::mp_set_contains<BooleanOrNumericalTags, T>::value;

/**
 * Truth values
 */

struct TrueTag
{
    static constexpr auto keyword = "true";
};

struct FalseTag
{
    static constexpr auto keyword = "false";
};

/**
 * Constructor tags
 */

struct BotTag
{
    static constexpr auto name = "Bot";
    static constexpr auto keyword = "c_bot";
};

struct TopTag
{
    static constexpr auto name = "Top";
    static constexpr auto keyword = "c_top";
};

template<tyr::formalism::FactKind T>
struct AtomicStateTag
{
    static constexpr std::string_view name = urd::joined_name<"AtomicState", T::name>;
    using FactKind = T;
};

template<tyr::formalism::FactKind T>
struct AtomicGoalTag
{
    static constexpr std::string_view name = urd::joined_name<"AtomicGoal", T::name>;
    using FactKind = T;
};

/// Fact kind of an atomic state or goal tag.
template<typename Tag>
using TagFactKind = typename Tag::FactKind;

struct IntersectionTag
{
    static constexpr auto name = "Intersection";
    static constexpr auto keyword = "c_and";
};

struct UnionTag
{
    static constexpr auto name = "Union";
    static constexpr auto keyword = "c_or";
};

struct NegationTag
{
    static constexpr auto name = "Negation";
    static constexpr auto keyword = "c_not";
};

struct ValueRestrictionTag
{
    static constexpr auto name = "ValueRestriction";
    static constexpr auto keyword = "c_all";
};

struct ExistentialQuantificationTag
{
    static constexpr auto name = "ExistentialQuantification";
    static constexpr auto keyword = "c_some";
};

struct AtLeastNumberRestrictionTag
{
    static constexpr auto name = "AtLeastNumberRestriction";
    static constexpr auto keyword = "c_at_least";
};

struct AtMostNumberRestrictionTag
{
    static constexpr auto name = "AtMostNumberRestriction";
    static constexpr auto keyword = "c_at_most";
};

struct ExactNumberRestrictionTag
{
    static constexpr auto name = "ExactNumberRestriction";
    static constexpr auto keyword = "c_exactly";
};

struct QualifiedAtLeastNumberRestrictionTag
{
    static constexpr auto name = "QualifiedAtLeastNumberRestriction";
    static constexpr auto keyword = AtLeastNumberRestrictionTag::keyword;
};

struct QualifiedAtMostNumberRestrictionTag
{
    static constexpr auto name = "QualifiedAtMostNumberRestriction";
    static constexpr auto keyword = AtMostNumberRestrictionTag::keyword;
};

struct QualifiedExactNumberRestrictionTag
{
    static constexpr auto name = "QualifiedExactNumberRestriction";
    static constexpr auto keyword = ExactNumberRestrictionTag::keyword;
};

struct RoleValueMapTag
{
    static constexpr auto name = "RoleValueMap";
    static constexpr auto keyword = "c_subset";
};

struct AgreementTag
{
    static constexpr auto name = "Agreement";
    static constexpr auto keyword = "c_same_as";
};

struct RoleFillersTag
{
    static constexpr auto name = "RoleFillers";
    static constexpr auto keyword = "c_fillers";
};

struct OneOfTag
{
    static constexpr auto name = "OneOf";
    static constexpr auto keyword = "c_one_of";
};

struct NominalTag
{
    static constexpr auto name = "Nominal";
    static constexpr auto keyword = "c_nominal";
};

struct UniversalTag
{
    static constexpr auto name = "Universal";
    static constexpr auto keyword = "r_universal";
};

struct ComplementTag
{
    static constexpr auto name = "Complement";
    static constexpr auto keyword = "r_complement";
};

struct InverseTag
{
    static constexpr auto name = "Inverse";
    static constexpr auto keyword = "r_inverse";
};

struct CompositionTag
{
    static constexpr auto name = "Composition";
    static constexpr auto keyword = "r_composition";
};

struct TransitiveClosureTag
{
    static constexpr auto name = "TransitiveClosure";
    static constexpr auto keyword = "r_transitive_closure";
};

struct ReflexiveTransitiveClosureTag
{
    static constexpr auto name = "ReflexiveTransitiveClosure";
    static constexpr auto keyword = "r_reflexive_transitive_closure";
};

struct RestrictionTag
{
    static constexpr auto name = "Restriction";
    static constexpr auto keyword = "r_restriction";
};

struct IdentityTag
{
    static constexpr auto name = "Identity";
    static constexpr auto keyword = "r_identity";
};

struct NonemptyTag
{
    static constexpr auto name = "Nonempty";
    static constexpr auto keyword = "b_nonempty";
};

struct CountTag
{
    static constexpr auto name = "Count";
    static constexpr auto keyword = "n_count";
};

struct DistanceTag
{
    static constexpr auto name = "Distance";
    static constexpr auto keyword = "n_distance";
};

/// The least value in the one column of a query (a Datalog head read with q_head), infinity if it has no row: the
/// bridge from a head to a numerical feature.
struct ValueTag
{
    static constexpr auto name = "Value";
    static constexpr auto keyword = "n_value";
};

struct ConceptAtomicStateSyntaxTag
{
    static constexpr auto keyword = "c_atomic_state";
};

struct ConceptAtomicGoalSyntaxTag
{
    static constexpr auto keyword = "c_atomic_goal";
};

struct RoleAtomicStateSyntaxTag
{
    static constexpr auto keyword = "r_atomic_state";
};

struct RoleAtomicGoalSyntaxTag
{
    static constexpr auto keyword = "r_atomic_goal";
};

struct BooleanAtomicStateSyntaxTag
{
    static constexpr auto keyword = "b_atomic_state";
};

struct BooleanAtomicGoalSyntaxTag
{
    static constexpr auto keyword = "b_atomic_goal";
};

struct ConceptIntersectionSyntaxTag
{
    static constexpr auto keyword = "c_and";
};

struct ConceptUnionSyntaxTag
{
    static constexpr auto keyword = "c_or";
};

struct RoleIntersectionSyntaxTag
{
    static constexpr auto keyword = "r_and";
};

struct RoleUnionSyntaxTag
{
    static constexpr auto keyword = "r_or";
};

struct ConceptRegisterSyntaxTag
{
    static constexpr auto keyword = "c_register";
};

struct RoleRegisterSyntaxTag
{
    static constexpr auto keyword = "r_register";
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
 * Constructors of the policy language: registers and call arguments
 */

template<CategoryTag Category>
struct Argument
{
    static constexpr std::string_view name = urd::joined_name<"Argument", Category::name>;
    using storage = urd::interned;
};

template<ConceptOrRoleTag Category>
struct Register
{
    static constexpr std::string_view name = urd::joined_name<"Register", Category::name>;
    using storage = urd::interned;
};

struct RegisterTag
{
    static constexpr auto name = "Register";
};

template<CategoryTag Category>
struct ArgumentTag
{
    static constexpr std::string_view name = urd::joined_name<"Argument", Category::name>;
    static constexpr auto keyword = []
    {
        if constexpr (std::same_as<Category, ConceptTag>)
            return "c_argument";
        else if constexpr (std::same_as<Category, RoleTag>)
            return "r_argument";
        else if constexpr (std::same_as<Category, BooleanTag>)
            return "b_argument";
        else
            return "n_argument";
    }();
};

/// Register and argument positions; `Register` and `Argument` name their constructors.
template<ConceptOrRoleTag Category>
struct RegisterSlot
{
    static constexpr std::string_view name = urd::joined_name<"RegisterSlot", Category::name>;
};

template<CategoryTag Category>
struct ArgumentSlot
{
    static constexpr std::string_view name = urd::joined_name<"ArgumentSlot", Category::name>;
};

template<ConceptOrRoleTag Category>
using RegisterIdentifier = urd::index<RegisterSlot<Category>>;

template<CategoryTag Category>
using ArgumentIdentifier = urd::index<ArgumentSlot<Category>>;

/**
 * Algebra and relational constructors: comparisons, constants, arithmetic, logic, projections and queries
 */

struct ComparisonTagMarker
{
};

struct BooleanEqTag : ComparisonTagMarker
{
    static constexpr auto name = "BooleanEq";
    using OperandCategory = BooleanTag;
    static constexpr auto keyword = "b_eq";
};

struct BooleanNeTag : ComparisonTagMarker
{
    static constexpr auto name = "BooleanNe";
    using OperandCategory = BooleanTag;
    static constexpr auto keyword = "b_neq";
};

struct BooleanLtTag : ComparisonTagMarker
{
    static constexpr auto name = "BooleanLt";
    using OperandCategory = BooleanTag;
    static constexpr auto keyword = "b_lt";
};

struct BooleanLeTag : ComparisonTagMarker
{
    static constexpr auto name = "BooleanLe";
    using OperandCategory = BooleanTag;
    static constexpr auto keyword = "b_le";
};

struct BooleanGtTag : ComparisonTagMarker
{
    static constexpr auto name = "BooleanGt";
    using OperandCategory = BooleanTag;
    static constexpr auto keyword = "b_gt";
};

struct BooleanGeTag : ComparisonTagMarker
{
    static constexpr auto name = "BooleanGe";
    using OperandCategory = BooleanTag;
    static constexpr auto keyword = "b_ge";
};

struct NumericalEqTag : ComparisonTagMarker
{
    static constexpr auto name = "NumericalEq";
    using OperandCategory = NumericalTag;
    static constexpr auto keyword = "n_eq";
};

struct NumericalNeTag : ComparisonTagMarker
{
    static constexpr auto name = "NumericalNe";
    using OperandCategory = NumericalTag;
    static constexpr auto keyword = "n_neq";
};

struct NumericalLtTag : ComparisonTagMarker
{
    static constexpr auto name = "NumericalLt";
    using OperandCategory = NumericalTag;
    static constexpr auto keyword = "n_lt";
};

struct NumericalLeTag : ComparisonTagMarker
{
    static constexpr auto name = "NumericalLe";
    using OperandCategory = NumericalTag;
    static constexpr auto keyword = "n_le";
};

struct NumericalGtTag : ComparisonTagMarker
{
    static constexpr auto name = "NumericalGt";
    using OperandCategory = NumericalTag;
    static constexpr auto keyword = "n_gt";
};

struct NumericalGeTag : ComparisonTagMarker
{
    static constexpr auto name = "NumericalGe";
    using OperandCategory = NumericalTag;
    static constexpr auto keyword = "n_ge";
};

template<CategoryTag Operand>
struct EqTagFor;

template<>
struct EqTagFor<BooleanTag>
{
    using Type = BooleanEqTag;
};

template<>
struct EqTagFor<NumericalTag>
{
    using Type = NumericalEqTag;
};

template<CategoryTag Operand>
using EqTag = typename EqTagFor<Operand>::Type;

template<CategoryTag Operand>
struct NeqTagFor;

template<>
struct NeqTagFor<BooleanTag>
{
    using Type = BooleanNeTag;
};

template<>
struct NeqTagFor<NumericalTag>
{
    using Type = NumericalNeTag;
};

template<CategoryTag Operand>
using NeqTag = typename NeqTagFor<Operand>::Type;

template<CategoryTag Operand>
struct LtTagFor;

template<>
struct LtTagFor<BooleanTag>
{
    using Type = BooleanLtTag;
};

template<>
struct LtTagFor<NumericalTag>
{
    using Type = NumericalLtTag;
};

template<CategoryTag Operand>
using LtTag = typename LtTagFor<Operand>::Type;

template<CategoryTag Operand>
struct LeTagFor;

template<>
struct LeTagFor<BooleanTag>
{
    using Type = BooleanLeTag;
};

template<>
struct LeTagFor<NumericalTag>
{
    using Type = NumericalLeTag;
};

template<CategoryTag Operand>
using LeTag = typename LeTagFor<Operand>::Type;

template<CategoryTag Operand>
struct GtTagFor;

template<>
struct GtTagFor<BooleanTag>
{
    using Type = BooleanGtTag;
};

template<>
struct GtTagFor<NumericalTag>
{
    using Type = NumericalGtTag;
};

template<CategoryTag Operand>
using GtTag = typename GtTagFor<Operand>::Type;

template<CategoryTag Operand>
struct GeTagFor;

template<>
struct GeTagFor<BooleanTag>
{
    using Type = BooleanGeTag;
};

template<>
struct GeTagFor<NumericalTag>
{
    using Type = NumericalGeTag;
};

template<CategoryTag Operand>
using GeTag = typename GeTagFor<Operand>::Type;

template<typename T>
concept ComparisonTag = std::derived_from<T, ComparisonTagMarker>;

template<ComparisonTag T>
using comparison_operand_t = typename T::OperandCategory;

struct BooleanConstantTag
{
    static constexpr auto name = "BooleanConstant";
    static constexpr auto keyword = "b_const";
};

struct NumericalConstantTag
{
    static constexpr auto name = "NumericalConstant";
    static constexpr auto keyword = "n_const";
};

struct NumericalBinaryTagMarker
{
};

struct AddTag : NumericalBinaryTagMarker
{
    static constexpr auto name = "Add";
    static constexpr auto keyword = "n_add";
};

struct SubTag : NumericalBinaryTagMarker
{
    static constexpr auto name = "Sub";
    static constexpr auto keyword = "n_sub";
};

struct MulTag : NumericalBinaryTagMarker
{
    static constexpr auto name = "Mul";
    static constexpr auto keyword = "n_mul";
};

struct DivTag : NumericalBinaryTagMarker
{
    static constexpr auto name = "Div";
    static constexpr auto keyword = "n_div";
};

struct MinTag : NumericalBinaryTagMarker
{
    static constexpr auto name = "Min";
    static constexpr auto keyword = "n_min";
};

struct MaxTag : NumericalBinaryTagMarker
{
    static constexpr auto name = "Max";
    static constexpr auto keyword = "n_max";
};

template<typename T>
concept NumericalBinaryTag = std::derived_from<T, NumericalBinaryTagMarker>;

struct LogicalBinaryTagMarker
{
};

struct AndTag : LogicalBinaryTagMarker
{
    static constexpr auto name = "And";
    static constexpr auto keyword = "b_and";
};

struct OrTag : LogicalBinaryTagMarker
{
    static constexpr auto name = "Or";
    static constexpr auto keyword = "b_or";
};

template<typename T>
concept LogicalBinaryTag = std::derived_from<T, LogicalBinaryTagMarker>;

struct NotTag
{
    static constexpr auto name = "Not";
    static constexpr auto keyword = "b_not";
};

// Relational expressions are intermediate queries, not a new feature category.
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

template<ConceptOrRoleTag Category>
struct QueryProjection
{
    static constexpr std::string_view name = urd::joined_name<"QueryProjection", Category::name>;
    using storage = urd::interned;
};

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

struct QueryConceptTag
{
    static constexpr auto name = "Concept";
    static constexpr auto keyword = "q_concept";
};

struct QueryRoleTag
{
    static constexpr auto name = "Role";
    static constexpr auto keyword = "q_role";
};

/// A Boolean as a nullary relation: its one row iff the Boolean holds.
struct QueryBooleanTag
{
    static constexpr auto name = "Boolean";
    static constexpr auto keyword = "q_boolean";
};

/// A numerical as a relation with one row, holding the value.
struct QueryNumericalTag
{
    static constexpr auto name = "Numerical";
    static constexpr auto keyword = "q_numerical";
};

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

/// The rows of a head relation of a Datalog program (DatalogProgram), with named columns.
struct QueryHeadTag
{
    static constexpr auto name = "Head";
    static constexpr auto keyword = "q_head";
};

/// A stratified Datalog program (tyr's Datalog records) whose input relations are queries.
struct DatalogProgram
{
    using storage = urd::interned;
    static constexpr auto name = "DatalogProgram";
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
                                                  QueryEmptyTag,
                                                  QueryHeadTag>;
static_assert(boost::mp11::mp_is_set<QueryConstructorTags>::value, "runir::kr::dl::QueryConstructorTags: each tag once");

/// The set operations: left_operand and right_operand of identical columns, and a SetPlan.
using QuerySetTags = boost::mp11::mp_list<QueryUnionTag, QueryDifferenceTag>;
static_assert(boost::mp11::mp_is_set<QuerySetTags>::value, "runir::kr::dl::QuerySetTags: each tag once");

using BaseConceptConstructorTags = boost::mp11::mp_list<BotTag,
                                                        TopTag,
                                                        AtomicStateTag<tyr::formalism::StaticTag>,
                                                        AtomicStateTag<tyr::formalism::FluentTag>,
                                                        AtomicStateTag<tyr::formalism::DerivedTag>,
                                                        AtomicGoalTag<tyr::formalism::StaticTag>,
                                                        AtomicGoalTag<tyr::formalism::FluentTag>,
                                                        AtomicGoalTag<tyr::formalism::DerivedTag>,
                                                        IntersectionTag,
                                                        UnionTag,
                                                        NegationTag,
                                                        ValueRestrictionTag,
                                                        ExistentialQuantificationTag,
                                                        AtLeastNumberRestrictionTag,
                                                        AtMostNumberRestrictionTag,
                                                        ExactNumberRestrictionTag,
                                                        QualifiedAtLeastNumberRestrictionTag,
                                                        QualifiedAtMostNumberRestrictionTag,
                                                        QualifiedExactNumberRestrictionTag,
                                                        RoleValueMapTag,
                                                        AgreementTag,
                                                        RoleFillersTag,
                                                        OneOfTag,
                                                        NominalTag>;
static_assert(boost::mp11::mp_is_set<BaseConceptConstructorTags>::value, "runir::kr::dl::BaseConceptConstructorTags: each tag once");

using BaseRoleConstructorTags = boost::mp11::mp_list<UniversalTag,
                                                     AtomicStateTag<tyr::formalism::StaticTag>,
                                                     AtomicStateTag<tyr::formalism::FluentTag>,
                                                     AtomicStateTag<tyr::formalism::DerivedTag>,
                                                     AtomicGoalTag<tyr::formalism::StaticTag>,
                                                     AtomicGoalTag<tyr::formalism::FluentTag>,
                                                     AtomicGoalTag<tyr::formalism::DerivedTag>,
                                                     IntersectionTag,
                                                     UnionTag,
                                                     ComplementTag,
                                                     InverseTag,
                                                     CompositionTag,
                                                     TransitiveClosureTag,
                                                     ReflexiveTransitiveClosureTag,
                                                     RestrictionTag,
                                                     IdentityTag>;
static_assert(boost::mp11::mp_is_set<BaseRoleConstructorTags>::value, "runir::kr::dl::BaseRoleConstructorTags: each tag once");

using BaseBooleanConstructorTags = boost::mp11::mp_list<AtomicStateTag<tyr::formalism::StaticTag>,
                                                        AtomicStateTag<tyr::formalism::FluentTag>,
                                                        AtomicStateTag<tyr::formalism::DerivedTag>,
                                                        AtomicGoalTag<tyr::formalism::StaticTag>,
                                                        AtomicGoalTag<tyr::formalism::FluentTag>,
                                                        AtomicGoalTag<tyr::formalism::DerivedTag>,
                                                        NonemptyTag>;
static_assert(boost::mp11::mp_is_set<BaseBooleanConstructorTags>::value, "runir::kr::dl::BaseBooleanConstructorTags: each tag once");

using BaseNumericalConstructorTags = boost::mp11::mp_list<CountTag, DistanceTag>;
static_assert(boost::mp11::mp_is_set<BaseNumericalConstructorTags>::value, "runir::kr::dl::BaseNumericalConstructorTags: each tag once");

using NumericalBinaryConstructorTags = boost::mp11::mp_list<AddTag, SubTag, MulTag, DivTag, MinTag, MaxTag>;
using ArithmeticConstructorTags = boost::mp11::mp_append<boost::mp11::mp_list<NumericalConstantTag>, NumericalBinaryConstructorTags>;

using ComparisonConstructorTags = boost::mp11::mp_list<EqTag<BooleanTag>,
                                                       NeqTag<BooleanTag>,
                                                       LtTag<BooleanTag>,
                                                       LeTag<BooleanTag>,
                                                       GtTag<BooleanTag>,
                                                       GeTag<BooleanTag>,
                                                       EqTag<NumericalTag>,
                                                       NeqTag<NumericalTag>,
                                                       LtTag<NumericalTag>,
                                                       LeTag<NumericalTag>,
                                                       GtTag<NumericalTag>,
                                                       GeTag<NumericalTag>>;

using LogicalConstructorTags = boost::mp11::mp_list<AndTag, OrTag, NotTag>;

/// Every language shares one constructor set; a language's parser rejects what it does not support.
using ConceptConstructorTags = boost::mp11::mp_append<BaseConceptConstructorTags, boost::mp11::mp_list<RegisterTag, ArgumentTag<ConceptTag>>>;
static_assert(boost::mp11::mp_is_set<ConceptConstructorTags>::value, "runir::kr::dl::ConceptConstructorTags: each tag once");
using RoleConstructorTags = boost::mp11::mp_append<BaseRoleConstructorTags, boost::mp11::mp_list<RegisterTag, ArgumentTag<RoleTag>>>;
static_assert(boost::mp11::mp_is_set<RoleConstructorTags>::value, "runir::kr::dl::RoleConstructorTags: each tag once");
using BooleanConstructorTags = boost::mp11::mp_append<BaseBooleanConstructorTags,
                                                      ComparisonConstructorTags,
                                                      boost::mp11::mp_list<BooleanConstantTag>,
                                                      LogicalConstructorTags,
                                                      boost::mp11::mp_list<ArgumentTag<BooleanTag>>>;
static_assert(boost::mp11::mp_is_set<BooleanConstructorTags>::value, "runir::kr::dl::BooleanConstructorTags: each tag once");
using NumericalConstructorTags =
    boost::mp11::mp_append<BaseNumericalConstructorTags, ArithmeticConstructorTags, boost::mp11::mp_list<ValueTag, ArgumentTag<NumericalTag>>>;
static_assert(boost::mp11::mp_is_set<NumericalConstructorTags>::value, "runir::kr::dl::NumericalConstructorTags: each tag once");

template<typename T>
concept ConceptConstructorTag = boost::mp11::mp_set_contains<ConceptConstructorTags, T>::value;

template<typename T>
concept RoleConstructorTag = boost::mp11::mp_set_contains<RoleConstructorTags, T>::value;

template<typename T>
concept BooleanConstructorTag = boost::mp11::mp_set_contains<BooleanConstructorTags, T>::value;

template<typename T>
concept NumericalConstructorTag = boost::mp11::mp_set_contains<NumericalConstructorTags, T>::value;

template<typename T>
concept BaseConceptConstructorTag = boost::mp11::mp_set_contains<BaseConceptConstructorTags, T>::value;

template<typename T>
concept BaseRoleConstructorTag = boost::mp11::mp_set_contains<BaseRoleConstructorTags, T>::value;

template<typename T>
concept BaseBooleanConstructorTag = boost::mp11::mp_set_contains<BaseBooleanConstructorTags, T>::value;

template<typename T>
concept BaseNumericalConstructorTag = boost::mp11::mp_set_contains<BaseNumericalConstructorTags, T>::value;

/// The entry of a per-category list (PerCategory in the order of CategoryTags) that belongs to Category.
template<CategoryTag Category, typename... PerCategory>
using by_category = boost::mp11::mp_at<boost::mp11::mp_list<PerCategory...>, boost::mp11::mp_find<CategoryTags, Category>>;

template<CategoryTag Category>
using BaseConstructorTags =
    by_category<Category, BaseConceptConstructorTags, BaseRoleConstructorTags, BaseBooleanConstructorTags, BaseNumericalConstructorTags>;

/**
 * Record shapes: the constructor tags whose records hold the same children (one data<> and view_mixin<> each).
 */

template<typename T>
concept NullaryConceptTag = std::same_as<T, BotTag> || std::same_as<T, TopTag>;

template<typename T>
concept AtomicTag = is_atomic_state_tag_v<T> || is_atomic_goal_tag_v<T>;

/// Two concepts: left and right.
template<typename T>
concept ConceptBinaryTag = std::same_as<T, IntersectionTag> || std::same_as<T, UnionTag>;

/// A role and the concept that qualifies it: role and qualifier.
template<typename T>
concept QuantificationTag = std::same_as<T, ValueRestrictionTag> || std::same_as<T, ExistentialQuantificationTag>;

/// A number and a role: n and role.
template<typename T>
concept NumberRestrictionTag =
    std::same_as<T, AtLeastNumberRestrictionTag> || std::same_as<T, AtMostNumberRestrictionTag> || std::same_as<T, ExactNumberRestrictionTag>;

/// A number, a role and the concept that qualifies it: n, role and qualifier.
template<typename T>
concept QualifiedNumberRestrictionTag = std::same_as<T, QualifiedAtLeastNumberRestrictionTag> || std::same_as<T, QualifiedAtMostNumberRestrictionTag>
                                        || std::same_as<T, QualifiedExactNumberRestrictionTag>;

/// Two roles, read as a concept: left and right.
template<typename T>
concept RoleComparisonTag = std::same_as<T, RoleValueMapTag> || std::same_as<T, AgreementTag>;

/// Two roles: left and right.
template<typename T>
concept RoleBinaryTag = std::same_as<T, IntersectionTag> || std::same_as<T, UnionTag> || std::same_as<T, CompositionTag>;

/// One role: operand.
template<typename T>
concept RoleUnaryTag =
    std::same_as<T, ComplementTag> || std::same_as<T, InverseTag> || std::same_as<T, TransitiveClosureTag> || std::same_as<T, ReflexiveTransitiveClosureTag>;

/**
 * Constructor records
 *
 * The semantic constructors and the two grammar forms share one set of records, Concept/Role/Boolean/Numerical<Family,
 * Tag>. A family names, as members, the constructor tags of each category (Tags<Category>) and how a record stores its
 * operands: Operand<Category> for a concept/role/boolean/numerical operand, Argument for the operand of count and
 * nonempty, Vertex and Edge for those of distance. SemanticFamily is below; GrammarFamily and CnfGrammarFamily are
 * declared with their non-terminals (syntax/grammar/declarations.hpp, syntax/cnf_grammar/declarations.hpp).
 */

/// Tag is a constructor of Category in Family.
template<typename Tag, typename Family, typename Category>
concept ConstructorOf = boost::mp11::mp_set_contains<typename Family::template Tags<Category>, Tag>::value;

template<typename Family, ConstructorOf<Family, ConceptTag> Tag>
struct Concept
{
    static constexpr std::string_view name = urd::joined_name<"Concept", Family::name, Tag::name>;
    using storage = urd::interned;
};

template<typename Family, ConstructorOf<Family, RoleTag> Tag>
struct Role
{
    static constexpr std::string_view name = urd::joined_name<"Role", Family::name, Tag::name>;
    using storage = urd::interned;
};

template<typename Family, ConstructorOf<Family, BooleanTag> Tag>
struct Boolean
{
    static constexpr std::string_view name = urd::joined_name<"Boolean", Family::name, Tag::name>;
    using storage = urd::interned;
};

template<typename Family, ConstructorOf<Family, NumericalTag> Tag>
struct Numerical
{
    static constexpr std::string_view name = urd::joined_name<"Numerical", Family::name, Tag::name>;
    using storage = urd::interned;
};

/// How a record of Family stores an operand of Category.
template<typename Family, CategoryTag Category>
using operand_t = typename Family::template Operand<Category>;

/// The counterparts, in a builder read through C, of Family's member types (its Operand<Category>, Argument, Vertex and
/// Edge): what its records hold by key, a builder holds as children. Specialized with each family, beside its builders.
template<typename Family, typename C>
struct family_children;

/// The counterpart of operand_t<Family, Category> in a builder read through C.
template<typename Family, CategoryTag Category, typename C>
using operand_child_t = typename family_children<Family, C>::template Operand<Category>;

/// The counterparts of Family's Argument, Vertex and Edge in a builder read through C.
template<typename Family, typename C>
using argument_child_t = typename family_children<Family, C>::Argument;
template<typename Family, typename C>
using vertex_child_t = typename family_children<Family, C>::Vertex;
template<typename Family, typename C>
using edge_child_t = typename family_children<Family, C>::Edge;

/// The record template of Category, quoted: fn<Family, Tag> is Concept<Family, Tag>, Role<Family, Tag>, ...
template<CategoryTag Category>
struct record_of;

template<>
struct record_of<ConceptTag>
{
    template<typename Family, typename Tag>
    using fn = Concept<Family, Tag>;
};

template<>
struct record_of<RoleTag>
{
    template<typename Family, typename Tag>
    using fn = Role<Family, Tag>;
};

template<>
struct record_of<BooleanTag>
{
    template<typename Family, typename Tag>
    using fn = Boolean<Family, Tag>;
};

template<>
struct record_of<NumericalTag>
{
    template<typename Family, typename Tag>
    using fn = Numerical<Family, Tag>;
};

/// The records of Category in Family. Only Category's tags are read (and only once Category is known), so a family may
/// name its records' types in its own members.
template<typename Family, CategoryTag Category>
using RecordTypes = boost::mp11::mp_transform_q<boost::mp11::mp_bind_front_q<record_of<Category>, Family>, typename Family::template Tags<Category>>;

template<CategoryTag Category>
struct Constructor
{
    static constexpr std::string_view name = urd::joined_name<"Constructor", Category::name>;
    using storage = urd::interned;
};

/// Semantic constructors: every constructor tag, operands interned as constructors, collections also as queries.
struct SemanticFamily
{
    static constexpr auto name = "Semantic";

    template<CategoryTag Category>
    using Tags = by_category<Category, ConceptConstructorTags, RoleConstructorTags, BooleanConstructorTags, NumericalConstructorTags>;

    template<CategoryTag Category>
    using Operand = urd::index<Constructor<Category>>;

    using Argument = urd::index_variant<boost::mp11::mp_list<Constructor<ConceptTag>, Constructor<RoleTag>, Query<>>>;
    /// Sources and targets of distance are k-column vertices (a concept is k = 1), edges 2k columns (a role is k = 1).
    using Vertex = urd::index_variant<boost::mp11::mp_list<Constructor<ConceptTag>, Query<>>>;
    using Edge = urd::index_variant<boost::mp11::mp_list<Constructor<RoleTag>, Query<>>>;
};

namespace detail
{

template<typename Derived, typename RepositoryTypes>
class BasicConstructorRepository;

}  // namespace detail

using ConceptTypes = RecordTypes<SemanticFamily, ConceptTag>;

using RoleTypes = RecordTypes<SemanticFamily, RoleTag>;

using BooleanTypes = RecordTypes<SemanticFamily, BooleanTag>;

using NumericalTypes = RecordTypes<SemanticFamily, NumericalTag>;

using ConstructorTypes = boost::mp11::mp_transform<Constructor, CategoryTags>;

using QueryTypes = boost::mp11::mp_transform<Query, QueryConstructorTags>;

using ReferenceTypes =
    boost::mp11::mp_list<Argument<ConceptTag>, Argument<RoleTag>, Argument<BooleanTag>, Argument<NumericalTag>, Register<ConceptTag>, Register<RoleTag>>;

using ConstructorRepositoryTypes =
    boost::mp11::mp_append<ConceptTypes,
                           RoleTypes,
                           BooleanTypes,
                           NumericalTypes,
                           ConstructorTypes,
                           ReferenceTypes,
                           QueryTypes,
                           boost::mp11::mp_list<Query<>, QueryColumn, QueryProjection<ConceptTag>, QueryProjection<RoleTag>, DatalogProgram>>;

/// The constructor repository of ConstructorRepositoryTypes (dl/syntax/repository.hpp), a class of its own.
class ConstructorRepository;

using ConstructorRepositoryPtr = std::shared_ptr<ConstructorRepository>;

template<ConstructorOf<SemanticFamily, ConceptTag> Tag>
using ConceptView = urd::index_view<Concept<SemanticFamily, Tag>, ConstructorRepository>;

template<ConstructorOf<SemanticFamily, RoleTag> Tag>
using RoleView = urd::index_view<Role<SemanticFamily, Tag>, ConstructorRepository>;

template<ConstructorOf<SemanticFamily, BooleanTag> Tag>
using BooleanView = urd::index_view<Boolean<SemanticFamily, Tag>, ConstructorRepository>;

template<ConstructorOf<SemanticFamily, NumericalTag> Tag>
using NumericalView = urd::index_view<Numerical<SemanticFamily, Tag>, ConstructorRepository>;

template<CategoryTag Category>
using ConstructorView = urd::index_view<Constructor<Category>, ConstructorRepository>;

using DatalogProgramView = urd::index_view<DatalogProgram, ConstructorRepository>;

template<typename Tag = void>
using QueryView = urd::index_view<Query<Tag>, ConstructorRepository>;

template<CategoryTag Category>
using ArgumentView = urd::index_view<Argument<Category>, ConstructorRepository>;

template<ConceptOrRoleTag Category>
using RegisterView = urd::index_view<Register<Category>, ConstructorRepository>;
}

/// Register and argument identifiers are positions, not references to stored records: a view reads them as they are.
template<runir::kr::dl::ConceptOrRoleTag Category>
struct urd::resolution<urd::index<runir::kr::dl::RegisterSlot<Category>>> : urd::resolution<std::size_t>
{
    template<typename C>
    static const urd::index<runir::kr::dl::RegisterSlot<Category>>& of(const urd::index<runir::kr::dl::RegisterSlot<Category>>& at,
                                                                       const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

template<runir::kr::dl::CategoryTag Category>
struct urd::resolution<urd::index<runir::kr::dl::ArgumentSlot<Category>>> : urd::resolution<std::size_t>
{
    template<typename C>
    static const urd::index<runir::kr::dl::ArgumentSlot<Category>>& of(const urd::index<runir::kr::dl::ArgumentSlot<Category>>& at,
                                                                       const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

/// The constructor repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/dl/syntax/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::dl::ConstructorRepository>
{
    using kinds = runir::kr::dl::ConstructorRepositoryTypes;
};

#endif
