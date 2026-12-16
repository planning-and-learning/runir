// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_AST_AST_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_AST_AST_HPP_

// The Boost.MPL/Variant limits for the AST variants (30 alternatives) are set for every translation unit by the kr
// target's compile definitions, so all units agree on them regardless of include order.

#include "runir/kr/arithmetic/declarations.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/measures/declarations.hpp"
#include "runir/kr/propositional/declarations.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <boost/mp11.hpp>
#include <boost/optional.hpp>
#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <string>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::description_logic::grammar::ast
{
/// A name as written, with its position in the source.
struct Identifier : boost::spirit::x3::position_tagged
{
    std::string text;

    Identifier& operator=(std::string value)
    {
        text = std::move(value);
        return *this;
    }
};

struct NumericReference : boost::spirit::x3::position_tagged
{
    ygg::uint_t value {};

    NumericReference& operator=(ygg::uint_t value_)
    {
        value = value_;
        return *this;
    }
};

template<typename... Alternatives>
struct PositionedVariant : boost::spirit::x3::position_tagged, boost::spirit::x3::variant<Alternatives...>
{
    using Base = boost::spirit::x3::variant<Alternatives...>;
    using Base::Base;
    using Base::operator=;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct ArgumentReference : PositionedVariant<NumericReference, Identifier>
{
    using Base = PositionedVariant<NumericReference, Identifier>;
    using Base::Base;
    using Base::operator=;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct RegisterReference : PositionedVariant<NumericReference, Identifier>
{
    using Base = PositionedVariant<NumericReference, Identifier>;
    using Base::Base;
    using Base::operator=;
};

template<runir::kr::description_logic::ValueCategoryTag Category, typename Tag = void>
struct Constructor;

using BaseAstConceptConstructorTags = boost::mp11::mp_list<runir::kr::description_logic::BotTag,
                                                           runir::kr::description_logic::TopTag,
                                                           runir::kr::description_logic::ConceptAtomicStateSyntaxTag,
                                                           runir::kr::description_logic::ConceptAtomicGoalSyntaxTag,
                                                           runir::kr::description_logic::ConceptIntersectionSyntaxTag,
                                                           runir::kr::description_logic::ConceptUnionSyntaxTag,
                                                           runir::kr::description_logic::NegationTag,
                                                           runir::kr::description_logic::ValueRestrictionTag,
                                                           runir::kr::description_logic::ExistentialQuantificationTag,
                                                           runir::kr::description_logic::AtLeastNumberRestrictionTag,
                                                           runir::kr::description_logic::AtMostNumberRestrictionTag,
                                                           runir::kr::description_logic::ExactNumberRestrictionTag,
                                                           runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag,
                                                           runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag,
                                                           runir::kr::description_logic::QualifiedExactNumberRestrictionTag,
                                                           runir::kr::description_logic::RoleValueMapTag,
                                                           runir::kr::description_logic::AgreementTag,
                                                           runir::kr::description_logic::RoleFillersTag,
                                                           runir::kr::description_logic::OneOfTag,
                                                           runir::kr::description_logic::NominalTag,
                                                           runir::kr::relational::expression::ProjectTag>;

using BaseAstRoleConstructorTags = boost::mp11::mp_list<runir::kr::description_logic::UniversalTag,
                                                        runir::kr::description_logic::RoleAtomicStateSyntaxTag,
                                                        runir::kr::description_logic::RoleAtomicGoalSyntaxTag,
                                                        runir::kr::description_logic::RoleIntersectionSyntaxTag,
                                                        runir::kr::description_logic::RoleUnionSyntaxTag,
                                                        runir::kr::description_logic::ComplementTag,
                                                        runir::kr::description_logic::InverseTag,
                                                        runir::kr::description_logic::CompositionTag,
                                                        runir::kr::description_logic::TransitiveClosureTag,
                                                        runir::kr::description_logic::ReflexiveTransitiveClosureTag,
                                                        runir::kr::description_logic::RestrictionTag,
                                                        runir::kr::description_logic::IdentityTag,
                                                        runir::kr::relational::expression::ProjectTag>;

using BaseAstBooleanConstructorTags =
    boost::mp11::mp_list<runir::kr::propositional::AtomicStateSyntaxTag, runir::kr::propositional::AtomicGoalSyntaxTag, runir::kr::measures::NonemptyTag>;

using BaseAstNumericalConstructorTags = boost::mp11::mp_list<runir::kr::measures::CountTag>;

using AstConceptConstructorTags =
    boost::mp11::mp_append<BaseAstConceptConstructorTags,
                           boost::mp11::mp_list<runir::kr::description_logic::RegisterSyntaxTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::ConceptTag>>>;
static_assert(boost::mp11::mp_is_set<AstConceptConstructorTags>::value, "runir::kr::description_logic::grammar::ast::AstConceptConstructorTags: each tag once");
using AstRoleConstructorTags =
    boost::mp11::mp_append<BaseAstRoleConstructorTags, boost::mp11::mp_list<runir::kr::description_logic::RegisterSyntaxTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::RoleTag>>>;
static_assert(boost::mp11::mp_is_set<AstRoleConstructorTags>::value, "runir::kr::description_logic::grammar::ast::AstRoleConstructorTags: each tag once");
/// The surface keywords of propositional and arithmetic expressions, which a module's or a classifier's features parse
/// to features of those languages.
using LogicalSyntaxTags = boost::mp11::mp_list<runir::kr::propositional::AndTag, runir::kr::propositional::OrTag>;
using BooleanComparisonSyntaxTags = boost::mp11::mp_list<runir::kr::propositional::BooleanEqTag, runir::kr::propositional::BooleanNeTag>;
using NumericalComparisonSyntaxTags = boost::mp11::mp_list<runir::kr::arithmetic::NumericalEqTag,
                                                           runir::kr::arithmetic::NumericalNeTag,
                                                           runir::kr::arithmetic::NumericalLtTag,
                                                           runir::kr::arithmetic::NumericalLeTag,
                                                           runir::kr::arithmetic::NumericalGtTag,
                                                           runir::kr::arithmetic::NumericalGeTag>;
using ArithmeticSyntaxTags = boost::mp11::mp_list<runir::kr::arithmetic::AddTag,
                                                  runir::kr::arithmetic::SubTag,
                                                  runir::kr::arithmetic::MulTag,
                                                  runir::kr::arithmetic::DivTag,
                                                  runir::kr::arithmetic::MinTag,
                                                  runir::kr::arithmetic::MaxTag>;

template<typename T>
concept LogicalSyntaxTag = boost::mp11::mp_contains<LogicalSyntaxTags, T>::value;

/// A comparison of two operands of the category OperandCategory.
template<typename T, typename OperandCategory>
concept ComparisonSyntaxTag = (std::same_as<OperandCategory, runir::kr::description_logic::BooleanTag> && boost::mp11::mp_contains<BooleanComparisonSyntaxTags, T>::value)
                              || (std::same_as<OperandCategory, runir::kr::description_logic::NumericalTag>
                                  && boost::mp11::mp_contains<NumericalComparisonSyntaxTags, T>::value);

template<typename T>
concept ArithmeticSyntaxTag = boost::mp11::mp_contains<ArithmeticSyntaxTags, T>::value;

using AstBooleanConstructorTags = boost::mp11::mp_append<BaseAstBooleanConstructorTags,
                                                         BooleanComparisonSyntaxTags,
                                                         NumericalComparisonSyntaxTags,
                                                         boost::mp11::mp_list<runir::kr::propositional::BooleanConstantTag>,
                                                         LogicalSyntaxTags,
                                                         boost::mp11::mp_list<runir::kr::propositional::NotTag>,
                                                         boost::mp11::mp_list<runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::BooleanTag>>>;
static_assert(boost::mp11::mp_is_set<AstBooleanConstructorTags>::value, "runir::kr::description_logic::grammar::ast::AstBooleanConstructorTags: each tag once");
using AstNumericalConstructorTags = boost::mp11::mp_append<BaseAstNumericalConstructorTags,
                                                           boost::mp11::mp_list<runir::kr::arithmetic::NumericalConstantTag>,
                                                           ArithmeticSyntaxTags,
                                                           boost::mp11::mp_list<runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::NumericalTag>>>;
static_assert(boost::mp11::mp_is_set<AstNumericalConstructorTags>::value, "runir::kr::description_logic::grammar::ast::AstNumericalConstructorTags: each tag once");

template<runir::kr::description_logic::ValueCategoryTag Category>
struct AstConstructorTags;

template<>
struct AstConstructorTags<runir::kr::description_logic::ConceptTag>
{
    using Type = AstConceptConstructorTags;
};

template<>
struct AstConstructorTags<runir::kr::description_logic::RoleTag>
{
    using Type = AstRoleConstructorTags;
};

template<>
struct AstConstructorTags<runir::kr::description_logic::BooleanTag>
{
    using Type = AstBooleanConstructorTags;
};

template<>
struct AstConstructorTags<runir::kr::description_logic::NumericalTag>
{
    using Type = AstNumericalConstructorTags;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
using AstConstructorTagsT = typename AstConstructorTags<Category>::Type;

template<runir::kr::description_logic::ValueCategoryTag Category>
struct AstConstructorAlternative
{
    template<typename Tag>
    using Type = boost::spirit::x3::forward_ast<Constructor<Category, Tag>>;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
using ConstructorVariantBase =
    boost::mp11::mp_apply<PositionedVariant, boost::mp11::mp_transform<AstConstructorAlternative<Category>::template Type, AstConstructorTagsT<Category>>>;

/// Defined before the constructors so that they can hold choices by value.
template<runir::kr::description_logic::ValueCategoryTag Category>
struct Constructor<Category, void> : ConstructorVariantBase<Category>
{
    using Base = ConstructorVariantBase<Category>;
    using Base::Base;
    using Base::operator=;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct NonTerminal : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier name;
};

/// A bare name in a policy expression: another feature of the module, of any category.
struct FeatureName : boost::spirit::x3::position_tagged
{
    Identifier name;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct ConstructorOrNonTerminal : PositionedVariant<NonTerminal<Category>, FeatureName, Constructor<Category>>
{
    using Base = PositionedVariant<NonTerminal<Category>, FeatureName, Constructor<Category>>;
    using Base::Base;
    using Base::operator=;
};

using ConceptChoice = ConstructorOrNonTerminal<runir::kr::description_logic::ConceptTag>;

using RoleChoice = ConstructorOrNonTerminal<runir::kr::description_logic::RoleTag>;

using BooleanChoice = ConstructorOrNonTerminal<runir::kr::description_logic::BooleanTag>;

using NumericalChoice = ConstructorOrNonTerminal<runir::kr::description_logic::NumericalTag>;

struct Query;

struct QueryAtomicState : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    urd::Store<urd::sequence<Identifier>> columns;
};

struct QueryAtomicGoal : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
    urd::Store<urd::sequence<Identifier>> columns;
};

struct QueryConcept : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Identifier>> columns;
    ConceptChoice operand;
};

struct QueryRole : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Identifier>> columns;
    RoleChoice operand;
};

template<typename Tag>
struct QueryBinary : boost::spirit::x3::position_tagged
{
    boost::spirit::x3::forward_ast<Query> left_operand;
    boost::spirit::x3::forward_ast<Query> right_operand;
};

using QueryJoin = QueryBinary<runir::kr::relational::expression::QueryJoinTag>;

using QueryUnion = QueryBinary<runir::kr::relational::expression::QueryUnionTag>;

using QueryDifference = QueryBinary<runir::kr::relational::expression::QueryDifferenceTag>;

template<typename Tag>
struct QueryColumns : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Identifier>> columns;
    boost::spirit::x3::forward_ast<Query> operand;
};

using QueryProject = QueryColumns<runir::kr::relational::expression::QueryProjectTag>;

using QueryRename = QueryColumns<runir::kr::relational::expression::QueryRenameTag>;

struct QuerySelectEqual : boost::spirit::x3::position_tagged
{
    Identifier left_column;
    Identifier right_column;
    boost::spirit::x3::forward_ast<Query> operand;
};

struct QuerySelectValue : boost::spirit::x3::position_tagged
{
    Identifier column;
    Identifier object_name;
    boost::spirit::x3::forward_ast<Query> operand;
};

struct QueryGenericJoin : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Identifier>> variable_order;
    urd::Store<urd::sequence<Identifier>> output_order;
    urd::Store<urd::sequence<boost::spirit::x3::forward_ast<Query>>> args;
};

struct QueryEmpty : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Identifier>> columns;
};

struct Query :
    PositionedVariant<QueryAtomicState,
                      QueryAtomicGoal,
                      boost::spirit::x3::forward_ast<QueryConcept>,
                      boost::spirit::x3::forward_ast<QueryRole>,
                      QueryJoin,
                      QueryProject,
                      QueryRename,
                      QuerySelectEqual,
                      QuerySelectValue,
                      QueryUnion,
                      QueryDifference,
                      QueryGenericJoin,
                      QueryEmpty>
{
    using storage = urd::interned;
    using Base = PositionedVariant<QueryAtomicState,
                                   QueryAtomicGoal,
                                   boost::spirit::x3::forward_ast<QueryConcept>,
                                   boost::spirit::x3::forward_ast<QueryRole>,
                                   QueryJoin,
                                   QueryProject,
                                   QueryRename,
                                   QuerySelectEqual,
                                   QuerySelectValue,
                                   QueryUnion,
                                   QueryDifference,
                                   QueryGenericJoin,
                                   QueryEmpty>;
    using Base::Base;
    using Base::operator=;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct Constructor<Category, runir::kr::relational::expression::ProjectTag> : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Identifier>> columns;
    Query operand;
};

using ConceptProject = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::relational::expression::ProjectTag>;

using RoleProject = Constructor<runir::kr::description_logic::RoleTag, runir::kr::relational::expression::ProjectTag>;

struct ConstructorOrNonTerminalVariant : PositionedVariant<ConceptChoice, RoleChoice, Query>
{
    using Base = PositionedVariant<ConceptChoice, RoleChoice, Query>;
    using Base::Base;
    using Base::operator=;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::BotTag> : boost::spirit::x3::position_tagged
{
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::TopTag> : boost::spirit::x3::position_tagged
{
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptAtomicStateSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptAtomicGoalSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptIntersectionSyntaxTag> : boost::spirit::x3::position_tagged
{
    ConceptChoice left_operand;
    ConceptChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptUnionSyntaxTag> : boost::spirit::x3::position_tagged
{
    ConceptChoice left_operand;
    ConceptChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::NegationTag> : boost::spirit::x3::position_tagged
{
    ConceptChoice operand;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ValueRestrictionTag> : boost::spirit::x3::position_tagged
{
    RoleChoice role;
    ConceptChoice qualifier;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ExistentialQuantificationTag> : boost::spirit::x3::position_tagged
{
    RoleChoice role;
    ConceptChoice qualifier;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AtLeastNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    RoleChoice role;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AtMostNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    RoleChoice role;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ExactNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    RoleChoice role;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    RoleChoice role;
    ConceptChoice qualifier;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    RoleChoice role;
    ConceptChoice qualifier;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedExactNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    RoleChoice role;
    ConceptChoice qualifier;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RoleValueMapTag> : boost::spirit::x3::position_tagged
{
    RoleChoice left_operand;
    RoleChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AgreementTag> : boost::spirit::x3::position_tagged
{
    RoleChoice left_operand;
    RoleChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RoleFillersTag> : boost::spirit::x3::position_tagged
{
    RoleChoice role;
    urd::Store<urd::sequence<Identifier>> object_names;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::OneOfTag> : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Identifier>> object_names;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::NominalTag> : boost::spirit::x3::position_tagged
{
    Identifier object_name;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct Constructor<Category, runir::kr::description_logic::ArgumentSyntaxTag<Category>> : boost::spirit::x3::position_tagged
{
    ArgumentReference<Category> argument;
};

template<>
struct Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RegisterSyntaxTag> : boost::spirit::x3::position_tagged
{
    RegisterReference<runir::kr::description_logic::ConceptTag> slot;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RegisterSyntaxTag> : boost::spirit::x3::position_tagged
{
    RegisterReference<runir::kr::description_logic::RoleTag> slot;
};

using ConceptBot = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::BotTag>;
using ConceptTop = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::TopTag>;
using ConceptAtomicState = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptAtomicStateSyntaxTag>;
using ConceptAtomicGoal = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptAtomicGoalSyntaxTag>;
using ConceptIntersection = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptIntersectionSyntaxTag>;
using ConceptUnion = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptUnionSyntaxTag>;
using ConceptNegation = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::NegationTag>;
using ConceptValueRestriction = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ValueRestrictionTag>;
using ConceptExistentialQuantification = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ExistentialQuantificationTag>;
using ConceptAtLeastNumberRestriction = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AtLeastNumberRestrictionTag>;
using ConceptAtMostNumberRestriction = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AtMostNumberRestrictionTag>;
using ConceptExactNumberRestriction = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ExactNumberRestrictionTag>;
using ConceptQualifiedAtLeastNumberRestriction = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag>;
using ConceptQualifiedAtMostNumberRestriction = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag>;
using ConceptQualifiedExactNumberRestriction = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedExactNumberRestrictionTag>;
using ConceptRoleValueMap = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RoleValueMapTag>;
using ConceptAgreement = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AgreementTag>;
using ConceptRoleFillers = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RoleFillersTag>;
using ConceptOneOf = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::OneOfTag>;
using ConceptNominal = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::NominalTag>;
using ConceptRegister = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RegisterSyntaxTag>;
using ConceptArgument = Constructor<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::ConceptTag>>;

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::UniversalTag> : boost::spirit::x3::position_tagged
{
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleAtomicStateSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleAtomicGoalSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleIntersectionSyntaxTag> : boost::spirit::x3::position_tagged
{
    RoleChoice left_operand;
    RoleChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleUnionSyntaxTag> : boost::spirit::x3::position_tagged
{
    RoleChoice left_operand;
    RoleChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::ComplementTag> : boost::spirit::x3::position_tagged
{
    RoleChoice operand;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::InverseTag> : boost::spirit::x3::position_tagged
{
    RoleChoice operand;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::CompositionTag> : boost::spirit::x3::position_tagged
{
    RoleChoice left_operand;
    RoleChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::TransitiveClosureTag> : boost::spirit::x3::position_tagged
{
    RoleChoice operand;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::ReflexiveTransitiveClosureTag> : boost::spirit::x3::position_tagged
{
    RoleChoice operand;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RestrictionTag> : boost::spirit::x3::position_tagged
{
    RoleChoice role;
    ConceptChoice qualifier;
};

template<>
struct Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::IdentityTag> : boost::spirit::x3::position_tagged
{
    ConceptChoice operand;
};

using RoleUniversal = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::UniversalTag>;
using RoleAtomicState = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleAtomicStateSyntaxTag>;
using RoleAtomicGoal = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleAtomicGoalSyntaxTag>;
using RoleIntersection = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleIntersectionSyntaxTag>;
using RoleUnion = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleUnionSyntaxTag>;
using RoleComplement = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::ComplementTag>;
using RoleInverse = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::InverseTag>;
using RoleComposition = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::CompositionTag>;
using RoleTransitiveClosure = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::TransitiveClosureTag>;
using RoleReflexiveTransitiveClosure = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::ReflexiveTransitiveClosureTag>;
using RoleRestriction = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RestrictionTag>;
using RoleIdentity = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::IdentityTag>;
using RoleRegister = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RegisterSyntaxTag>;
using RoleArgument = Constructor<runir::kr::description_logic::RoleTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::RoleTag>>;

template<>
struct Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::AtomicStateSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
};

template<>
struct Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::AtomicGoalSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
};

template<>
struct Constructor<runir::kr::description_logic::BooleanTag, runir::kr::measures::NonemptyTag> : boost::spirit::x3::position_tagged
{
    ConstructorOrNonTerminalVariant operand;
};

template<ComparisonSyntaxTag<runir::kr::description_logic::BooleanTag> Tag>
struct Constructor<runir::kr::description_logic::BooleanTag, Tag> : boost::spirit::x3::position_tagged
{
    BooleanChoice left_operand;
    BooleanChoice right_operand;
};

template<ComparisonSyntaxTag<runir::kr::description_logic::NumericalTag> Tag>
struct Constructor<runir::kr::description_logic::BooleanTag, Tag> : boost::spirit::x3::position_tagged
{
    NumericalChoice left_operand;
    NumericalChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::BooleanConstantTag> : boost::spirit::x3::position_tagged
{
    bool value = false;
};

template<LogicalSyntaxTag Tag>
struct Constructor<runir::kr::description_logic::BooleanTag, Tag> : boost::spirit::x3::position_tagged
{
    BooleanChoice left_operand;
    BooleanChoice right_operand;
};

template<>
struct Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::NotTag> : boost::spirit::x3::position_tagged
{
    BooleanChoice operand;
};

using BooleanAtomicState = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::AtomicStateSyntaxTag>;
using BooleanAtomicGoal = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::AtomicGoalSyntaxTag>;
using BooleanNonempty = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::measures::NonemptyTag>;
using BooleanEq = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::BooleanEqTag>;
using BooleanNeq = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::BooleanNeTag>;
using NumericalEq = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalEqTag>;
using NumericalNeq = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalNeTag>;
using NumericalLt = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalLtTag>;
using NumericalLe = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalLeTag>;
using NumericalGt = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalGtTag>;
using NumericalGe = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalGeTag>;
using BooleanConstant = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::BooleanConstantTag>;
using BooleanAnd = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::AndTag>;
using BooleanOr = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::OrTag>;
using BooleanNot = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::propositional::NotTag>;
using BooleanArgument = Constructor<runir::kr::description_logic::BooleanTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::BooleanTag>>;

template<>
struct Constructor<runir::kr::description_logic::NumericalTag, runir::kr::measures::CountTag> : boost::spirit::x3::position_tagged
{
    ConstructorOrNonTerminalVariant operand;
};

template<>
struct Constructor<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::NumericalConstantTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t value = 0;
};

template<ArithmeticSyntaxTag Tag>
struct Constructor<runir::kr::description_logic::NumericalTag, Tag> : boost::spirit::x3::position_tagged
{
    NumericalChoice left_operand;
    NumericalChoice right_operand;
};

using NumericalCount = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::measures::CountTag>;
using NumericalConstant = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::NumericalConstantTag>;
using NumericalAdd = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::AddTag>;
using NumericalSub = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::SubTag>;
using NumericalMul = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::MulTag>;
using NumericalDiv = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::DivTag>;
using NumericalMin = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::MinTag>;
using NumericalMax = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::MaxTag>;
using NumericalArgument = Constructor<runir::kr::description_logic::NumericalTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::NumericalTag>>;

template<runir::kr::description_logic::ValueCategoryTag Category>
struct DerivationRule : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    using CategoryTag = Category;

    NonTerminal<Category> lhs;
    urd::Store<urd::sequence<ConstructorOrNonTerminal<Category>>> rhs;
};

struct DerivationRuleVariant :
    PositionedVariant<DerivationRule<runir::kr::description_logic::ConceptTag>,
                      DerivationRule<runir::kr::description_logic::RoleTag>,
                      DerivationRule<runir::kr::description_logic::BooleanTag>,
                      DerivationRule<runir::kr::description_logic::NumericalTag>>
{
    using Base = PositionedVariant<DerivationRule<runir::kr::description_logic::ConceptTag>,
                                   DerivationRule<runir::kr::description_logic::RoleTag>,
                                   DerivationRule<runir::kr::description_logic::BooleanTag>,
                                   DerivationRule<runir::kr::description_logic::NumericalTag>>;
    using Base::Base;
    using Base::operator=;
};

struct Grammar : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    urd::Store<urd::sequence<DerivationRuleVariant>> rules;
};

using ConceptConstructor = Constructor<runir::kr::description_logic::ConceptTag>;

using RoleConstructor = Constructor<runir::kr::description_logic::RoleTag>;

using BooleanConstructor = Constructor<runir::kr::description_logic::BooleanTag>;

using NumericalConstructor = Constructor<runir::kr::description_logic::NumericalTag>;

}  // namespace runir::kr::description_logic::grammar::ast

#endif
