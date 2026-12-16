// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DECLARATIONS_HPP_
#define RUNIR_DECLARATIONS_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/description_logic/categories.hpp"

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

namespace runir::kr::description_logic
{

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
 * Inputs: names whose values the evaluation context supplies (a textbook concept or role name). The feature hub binds
 * each to a feature of another language (a register, a call argument, ...); its identifier is that feature's, opaque
 * here. It prints as that feature where the hub formats (scoped_input_printer).
 */

struct InputTag
{
    static constexpr auto name = "Input";
};

template<CategoryTag Category>
struct InputSlot
{
    static constexpr std::string_view name = urd::joined_name<"InputSlot", Category::name>;
};

template<CategoryTag Category>
using InputIdentifier = urd::index<InputSlot<Category>>;

template<CategoryTag Category>
struct Input
{
    static constexpr std::string_view name = urd::joined_name<"Input", Category::name>;
    using storage = urd::interned;
};

/**
 * The surface syntax of registers and call arguments, which the parser binds to inputs.
 */

struct RegisterSyntaxTag
{
    static constexpr auto name = "Register";
};

template<ValueCategoryTag Category>
struct ArgumentSyntaxTag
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

/// Register and argument positions, which register values and call arguments are indexed by.
template<ConceptOrRoleTag Category>
struct RegisterSlot
{
    static constexpr std::string_view name = urd::joined_name<"RegisterSlot", Category::name>;
};

template<ValueCategoryTag Category>
struct ArgumentSlot
{
    static constexpr std::string_view name = urd::joined_name<"ArgumentSlot", Category::name>;
};

template<ConceptOrRoleTag Category>
using RegisterIdentifier = urd::index<RegisterSlot<Category>>;

template<ValueCategoryTag Category>
using ArgumentIdentifier = urd::index<ArgumentSlot<Category>>;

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
static_assert(boost::mp11::mp_is_set<BaseConceptConstructorTags>::value, "runir::kr::description_logic::BaseConceptConstructorTags: each tag once");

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
static_assert(boost::mp11::mp_is_set<BaseRoleConstructorTags>::value, "runir::kr::description_logic::BaseRoleConstructorTags: each tag once");

/// Every language shares one constructor set; a language's parser rejects what it does not support.
using ConceptConstructorTags = boost::mp11::mp_append<BaseConceptConstructorTags, boost::mp11::mp_list<InputTag>>;
static_assert(boost::mp11::mp_is_set<ConceptConstructorTags>::value, "runir::kr::description_logic::ConceptConstructorTags: each tag once");
using RoleConstructorTags = boost::mp11::mp_append<BaseRoleConstructorTags, boost::mp11::mp_list<InputTag>>;
static_assert(boost::mp11::mp_is_set<RoleConstructorTags>::value, "runir::kr::description_logic::RoleConstructorTags: each tag once");

template<typename T>
concept ConceptConstructorTag = boost::mp11::mp_set_contains<ConceptConstructorTags, T>::value;

template<typename T>
concept RoleConstructorTag = boost::mp11::mp_set_contains<RoleConstructorTags, T>::value;

template<typename T>
concept BaseConceptConstructorTag = boost::mp11::mp_set_contains<BaseConceptConstructorTags, T>::value;

template<typename T>
concept BaseRoleConstructorTag = boost::mp11::mp_set_contains<BaseRoleConstructorTags, T>::value;

/// The entry of a per-category list (PerCategory in the order of CategoryTags) that belongs to Category.
template<CategoryTag Category, typename... PerCategory>
using by_category = boost::mp11::mp_at<boost::mp11::mp_list<PerCategory...>, boost::mp11::mp_find<CategoryTags, Category>>;

template<CategoryTag Category>
using BaseConstructorTags =
    by_category<Category, BaseConceptConstructorTags, BaseRoleConstructorTags>;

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
 * The semantic constructors and the two grammar forms share one set of records, Concept/Role<Family,
 * Tag>. A family names, as members, the constructor tags of each category (Tags<Category>) and how a record stores its
 * operands: Operand<Category> for a concept or role operand. SemanticFamily is below; GrammarFamily and CnfGrammarFamily are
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

/// How a record of Family stores an operand of Category.
template<typename Family, CategoryTag Category>
using operand_t = typename Family::template Operand<Category>;

/// The counterparts, in a builder read through C, of Family's member types (its Operand<Category>): what its records hold by key, a builder holds as children. Specialized with each family, beside its builders.
template<typename Family, typename C>
struct family_children;

/// The counterpart of operand_t<Family, Category> in a builder read through C.
template<typename Family, CategoryTag Category, typename C>
using operand_child_t = typename family_children<Family, C>::template Operand<Category>;

/// The record template of Category, quoted: fn<Family, Tag> is Concept<Family, Tag> or Role<Family, Tag>.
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
    using Tags = by_category<Category, ConceptConstructorTags, RoleConstructorTags>;

    template<CategoryTag Category>
    using Operand = urd::index<Constructor<Category>>;
};

using ConceptTypes = RecordTypes<SemanticFamily, ConceptTag>;

using RoleTypes = RecordTypes<SemanticFamily, RoleTag>;

using ConstructorTypes = boost::mp11::mp_transform<Constructor, CategoryTags>;

using InputTypes = boost::mp11::mp_transform<Input, CategoryTags>;

using RepositoryTypes =
boost::mp11::mp_append<ConceptTypes, RoleTypes, ConstructorTypes, InputTypes>;

/// The constructor repository of RepositoryTypes (description_logic/syntax/repository.hpp), a class of its own.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

template<ConstructorOf<SemanticFamily, ConceptTag> Tag>
using ConceptView = urd::index_view<Concept<SemanticFamily, Tag>, Repository>;

template<ConstructorOf<SemanticFamily, RoleTag> Tag>
using RoleView = urd::index_view<Role<SemanticFamily, Tag>, Repository>;

template<CategoryTag Category>
using ConstructorView = urd::index_view<Constructor<Category>, Repository>;

template<CategoryTag Category>
using InputView = urd::index_view<Input<Category>, Repository>;
}

/// Input, register and argument identifiers are positions, not references to stored records: a view reads them as they are.
template<runir::kr::description_logic::CategoryTag Category>
struct urd::resolution<urd::index<runir::kr::description_logic::InputSlot<Category>>> : urd::resolution<std::size_t>
{
    template<typename C>
    static const urd::index<runir::kr::description_logic::InputSlot<Category>>& of(const urd::index<runir::kr::description_logic::InputSlot<Category>>& at,
                                                                    const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

template<runir::kr::description_logic::ConceptOrRoleTag Category>
struct urd::resolution<urd::index<runir::kr::description_logic::RegisterSlot<Category>>> : urd::resolution<std::size_t>
{
    template<typename C>
    static const urd::index<runir::kr::description_logic::RegisterSlot<Category>>& of(const urd::index<runir::kr::description_logic::RegisterSlot<Category>>& at,
                                                                       const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct urd::resolution<urd::index<runir::kr::description_logic::ArgumentSlot<Category>>> : urd::resolution<std::size_t>
{
    template<typename C>
    static const urd::index<runir::kr::description_logic::ArgumentSlot<Category>>& of(const urd::index<runir::kr::description_logic::ArgumentSlot<Category>>& at,
                                                                       const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

/// The constructor repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/description_logic/syntax/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::description_logic::Repository>
{
    using kinds = runir::kr::description_logic::RepositoryTypes;
};

#endif
