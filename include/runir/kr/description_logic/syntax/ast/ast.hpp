// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_AST_AST_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/syntax/ast/ast_fwd.hpp"

#include <boost/mp11.hpp>
#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/core/config.hpp>

/// The abstract syntax of description logics: concepts and roles. An operand is a relation expression of any language
/// (features/syntax/ast/ast.hpp), a concept or role of description logics among them; the parser of a feature reads
/// one of another language, or a feature name, as an input of the arity of the operand.
namespace runir::kr::description_logic::ast
{
using runir::kr::features::ast::Identifier;
using runir::kr::features::ast::PositionedVariant;

/// A concept or role operand.
using Operand = runir::kr::features::ast::RelationOperand;

template<ConceptOrRoleTag Category, typename Tag = void>
struct Constructor;

using ConceptConstructorTags = boost::mp11::mp_list<BotTag,
                                                    TopTag,
                                                    ConceptAtomicStateSyntaxTag,
                                                    ConceptAtomicGoalSyntaxTag,
                                                    ConceptIntersectionSyntaxTag,
                                                    ConceptUnionSyntaxTag,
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

using RoleConstructorTags = boost::mp11::mp_list<UniversalTag,
                                                 RoleAtomicStateSyntaxTag,
                                                 RoleAtomicGoalSyntaxTag,
                                                 RoleIntersectionSyntaxTag,
                                                 RoleUnionSyntaxTag,
                                                 ComplementTag,
                                                 InverseTag,
                                                 CompositionTag,
                                                 TransitiveClosureTag,
                                                 ReflexiveTransitiveClosureTag,
                                                 RestrictionTag,
                                                 IdentityTag>;

template<ConceptOrRoleTag Category>
using ConstructorTags = std::conditional_t<std::same_as<Category, ConceptTag>, ConceptConstructorTags, RoleConstructorTags>;

template<ConceptOrRoleTag Category>
struct ConstructorAlternative
{
    template<typename Tag>
    using Type = boost::spirit::x3::forward_ast<Constructor<Category, Tag>>;
};

template<ConceptOrRoleTag Category>
using ConstructorVariantBase =
    boost::mp11::mp_apply<PositionedVariant, boost::mp11::mp_transform<ConstructorAlternative<Category>::template Type, ConstructorTags<Category>>>;

/// A concept or a role: one of Category's constructors.
template<ConceptOrRoleTag Category>
struct Constructor<Category, void> : ConstructorVariantBase<Category>
{
    using Base = ConstructorVariantBase<Category>;
    using Base::Base;
    using Base::operator=;
};

template<>
struct Constructor<ConceptTag, BotTag> : boost::spirit::x3::position_tagged
{
};

template<>
struct Constructor<ConceptTag, TopTag> : boost::spirit::x3::position_tagged
{
};

template<>
struct Constructor<ConceptTag, ConceptAtomicStateSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
};

template<>
struct Constructor<ConceptTag, ConceptAtomicGoalSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
};

template<>
struct Constructor<ConceptTag, ConceptIntersectionSyntaxTag> : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

template<>
struct Constructor<ConceptTag, ConceptUnionSyntaxTag> : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

template<>
struct Constructor<ConceptTag, NegationTag> : boost::spirit::x3::position_tagged
{
    Operand operand;
};

template<>
struct Constructor<ConceptTag, ValueRestrictionTag> : boost::spirit::x3::position_tagged
{
    Operand role;
    Operand qualifier;
};

template<>
struct Constructor<ConceptTag, ExistentialQuantificationTag> : boost::spirit::x3::position_tagged
{
    Operand role;
    Operand qualifier;
};

template<>
struct Constructor<ConceptTag, AtLeastNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    Operand role;
};

template<>
struct Constructor<ConceptTag, AtMostNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    Operand role;
};

template<>
struct Constructor<ConceptTag, ExactNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    Operand role;
};

template<>
struct Constructor<ConceptTag, QualifiedAtLeastNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    Operand role;
    Operand qualifier;
};

template<>
struct Constructor<ConceptTag, QualifiedAtMostNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    Operand role;
    Operand qualifier;
};

template<>
struct Constructor<ConceptTag, QualifiedExactNumberRestrictionTag> : boost::spirit::x3::position_tagged
{
    ygg::uint_t n = 0;
    Operand role;
    Operand qualifier;
};

template<>
struct Constructor<ConceptTag, RoleValueMapTag> : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

template<>
struct Constructor<ConceptTag, AgreementTag> : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

template<>
struct Constructor<ConceptTag, RoleFillersTag> : boost::spirit::x3::position_tagged
{
    Operand role;
    urd::Store<urd::sequence<Identifier>> object_names;
};

template<>
struct Constructor<ConceptTag, OneOfTag> : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Identifier>> object_names;
};

template<>
struct Constructor<ConceptTag, NominalTag> : boost::spirit::x3::position_tagged
{
    Identifier object_name;
};

using ConceptBot = Constructor<ConceptTag, BotTag>;
using ConceptTop = Constructor<ConceptTag, TopTag>;
using ConceptAtomicState = Constructor<ConceptTag, ConceptAtomicStateSyntaxTag>;
using ConceptAtomicGoal = Constructor<ConceptTag, ConceptAtomicGoalSyntaxTag>;
using ConceptIntersection = Constructor<ConceptTag, ConceptIntersectionSyntaxTag>;
using ConceptUnion = Constructor<ConceptTag, ConceptUnionSyntaxTag>;
using ConceptNegation = Constructor<ConceptTag, NegationTag>;
using ConceptValueRestriction = Constructor<ConceptTag, ValueRestrictionTag>;
using ConceptExistentialQuantification = Constructor<ConceptTag, ExistentialQuantificationTag>;
using ConceptAtLeastNumberRestriction = Constructor<ConceptTag, AtLeastNumberRestrictionTag>;
using ConceptAtMostNumberRestriction = Constructor<ConceptTag, AtMostNumberRestrictionTag>;
using ConceptExactNumberRestriction = Constructor<ConceptTag, ExactNumberRestrictionTag>;
using ConceptQualifiedAtLeastNumberRestriction = Constructor<ConceptTag, QualifiedAtLeastNumberRestrictionTag>;
using ConceptQualifiedAtMostNumberRestriction = Constructor<ConceptTag, QualifiedAtMostNumberRestrictionTag>;
using ConceptQualifiedExactNumberRestriction = Constructor<ConceptTag, QualifiedExactNumberRestrictionTag>;
using ConceptRoleValueMap = Constructor<ConceptTag, RoleValueMapTag>;
using ConceptAgreement = Constructor<ConceptTag, AgreementTag>;
using ConceptRoleFillers = Constructor<ConceptTag, RoleFillersTag>;
using ConceptOneOf = Constructor<ConceptTag, OneOfTag>;
using ConceptNominal = Constructor<ConceptTag, NominalTag>;

template<>
struct Constructor<RoleTag, UniversalTag> : boost::spirit::x3::position_tagged
{
};

template<>
struct Constructor<RoleTag, RoleAtomicStateSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
};

template<>
struct Constructor<RoleTag, RoleAtomicGoalSyntaxTag> : boost::spirit::x3::position_tagged
{
    Identifier predicate_name;
    bool polarity = false;
};

template<>
struct Constructor<RoleTag, RoleIntersectionSyntaxTag> : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

template<>
struct Constructor<RoleTag, RoleUnionSyntaxTag> : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

template<>
struct Constructor<RoleTag, ComplementTag> : boost::spirit::x3::position_tagged
{
    Operand operand;
};

template<>
struct Constructor<RoleTag, InverseTag> : boost::spirit::x3::position_tagged
{
    Operand operand;
};

template<>
struct Constructor<RoleTag, CompositionTag> : boost::spirit::x3::position_tagged
{
    Operand left_operand;
    Operand right_operand;
};

template<>
struct Constructor<RoleTag, TransitiveClosureTag> : boost::spirit::x3::position_tagged
{
    Operand operand;
};

template<>
struct Constructor<RoleTag, ReflexiveTransitiveClosureTag> : boost::spirit::x3::position_tagged
{
    Operand operand;
};

template<>
struct Constructor<RoleTag, RestrictionTag> : boost::spirit::x3::position_tagged
{
    Operand role;
    Operand qualifier;
};

template<>
struct Constructor<RoleTag, IdentityTag> : boost::spirit::x3::position_tagged
{
    Operand operand;
};

using RoleUniversal = Constructor<RoleTag, UniversalTag>;
using RoleAtomicState = Constructor<RoleTag, RoleAtomicStateSyntaxTag>;
using RoleAtomicGoal = Constructor<RoleTag, RoleAtomicGoalSyntaxTag>;
using RoleIntersection = Constructor<RoleTag, RoleIntersectionSyntaxTag>;
using RoleUnion = Constructor<RoleTag, RoleUnionSyntaxTag>;
using RoleComplement = Constructor<RoleTag, ComplementTag>;
using RoleInverse = Constructor<RoleTag, InverseTag>;
using RoleComposition = Constructor<RoleTag, CompositionTag>;
using RoleTransitiveClosure = Constructor<RoleTag, TransitiveClosureTag>;
using RoleReflexiveTransitiveClosure = Constructor<RoleTag, ReflexiveTransitiveClosureTag>;
using RoleRestriction = Constructor<RoleTag, RestrictionTag>;
using RoleIdentity = Constructor<RoleTag, IdentityTag>;

using ConceptConstructor = Constructor<ConceptTag>;

using RoleConstructor = Constructor<RoleTag>;

}  // namespace runir::kr::description_logic::ast

#endif
