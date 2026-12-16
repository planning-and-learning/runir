// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_PARSER_PARSER_DEF_HPP_

#include "runir/kr/description_logic/syntax/parser/parser.hpp"
#include "runir/kr/description_logic/syntax/parser/ast_adapted.hpp"

namespace runir::kr::description_logic::parser::rules
{

using namespace runir::kr::features::parser::rules;

template<ConceptOrRoleTag Category, typename Tag>
using tag_type = boost::spirit::x3::rule<ConstructorClass<Category>, ast::Constructor<Category, Tag>>;

template<ConceptOrRoleTag Category, typename Tag, typename Parser>
constexpr auto rule(const Parser& parser)
{ return tag_type<Category, Tag> { Tag::keyword } = parser; }

constexpr auto operand = relation_expression;

// Longer overloads first: the qualified number restrictions backtrack on their final operand.
constexpr auto concept__def =
    rule<ConceptTag, BotTag>(constructor(BotTag::keyword, boost::spirit::x3::attr(ast::ConceptBot {})))
    | rule<ConceptTag, TopTag>(constructor(TopTag::keyword, boost::spirit::x3::attr(ast::ConceptTop {})))
    | rule<ConceptTag, ConceptAtomicStateSyntaxTag>(constructor(ConceptAtomicStateSyntaxTag::keyword, predicate_name_string))
    | rule<ConceptTag, ConceptAtomicGoalSyntaxTag>(constructor(ConceptAtomicGoalSyntaxTag::keyword, predicate_name_string > truth_value))
    | rule<ConceptTag, ConceptIntersectionSyntaxTag>(constructor(ConceptIntersectionSyntaxTag::keyword, operand > operand))
    | rule<ConceptTag, ConceptUnionSyntaxTag>(constructor(ConceptUnionSyntaxTag::keyword, operand > operand))
    | rule<ConceptTag, NegationTag>(constructor(NegationTag::keyword, operand))
    | rule<ConceptTag, ValueRestrictionTag>(constructor(ValueRestrictionTag::keyword, operand > operand))
    | rule<ConceptTag, ExistentialQuantificationTag>(constructor(ExistentialQuantificationTag::keyword, operand > operand))
    | rule<ConceptTag, QualifiedAtLeastNumberRestrictionTag>(
        context(QualifiedAtLeastNumberRestrictionTag::keyword)[lit("(") >> ((keyword(QualifiedAtLeastNumberRestrictionTag::keyword) > unsigned_integer > operand) >> operand) > lit(")")])
    | rule<ConceptTag, QualifiedAtMostNumberRestrictionTag>(
        context(QualifiedAtMostNumberRestrictionTag::keyword)[lit("(") >> ((keyword(QualifiedAtMostNumberRestrictionTag::keyword) > unsigned_integer > operand) >> operand) > lit(")")])
    | rule<ConceptTag, QualifiedExactNumberRestrictionTag>(
        context(QualifiedExactNumberRestrictionTag::keyword)[lit("(") >> ((keyword(QualifiedExactNumberRestrictionTag::keyword) > unsigned_integer > operand) >> operand) > lit(")")])
    | rule<ConceptTag, AtLeastNumberRestrictionTag>(constructor(AtLeastNumberRestrictionTag::keyword, unsigned_integer > operand))
    | rule<ConceptTag, AtMostNumberRestrictionTag>(constructor(AtMostNumberRestrictionTag::keyword, unsigned_integer > operand))
    | rule<ConceptTag, ExactNumberRestrictionTag>(constructor(ExactNumberRestrictionTag::keyword, unsigned_integer > operand))
    | rule<ConceptTag, RoleValueMapTag>(constructor(RoleValueMapTag::keyword, operand > operand))
    | rule<ConceptTag, AgreementTag>(constructor(AgreementTag::keyword, operand > operand))
    | rule<ConceptTag, RoleFillersTag>(constructor(RoleFillersTag::keyword, operand > object_names))
    | rule<ConceptTag, OneOfTag>(constructor(OneOfTag::keyword, object_names))
    | rule<ConceptTag, NominalTag>(constructor(NominalTag::keyword, object_name_string));

constexpr auto role_def = rule<RoleTag, UniversalTag>(constructor(UniversalTag::keyword, boost::spirit::x3::attr(ast::RoleUniversal {})))
                          | rule<RoleTag, RoleAtomicStateSyntaxTag>(constructor(RoleAtomicStateSyntaxTag::keyword, predicate_name_string))
                          | rule<RoleTag, RoleAtomicGoalSyntaxTag>(constructor(RoleAtomicGoalSyntaxTag::keyword, predicate_name_string > truth_value))
                          | rule<RoleTag, RoleIntersectionSyntaxTag>(constructor(RoleIntersectionSyntaxTag::keyword, operand > operand))
                          | rule<RoleTag, RoleUnionSyntaxTag>(constructor(RoleUnionSyntaxTag::keyword, operand > operand))
                          | rule<RoleTag, ComplementTag>(constructor(ComplementTag::keyword, operand))
                          | rule<RoleTag, InverseTag>(constructor(InverseTag::keyword, operand))
                          | rule<RoleTag, CompositionTag>(constructor(CompositionTag::keyword, operand > operand))
                          | rule<RoleTag, TransitiveClosureTag>(constructor(TransitiveClosureTag::keyword, operand))
                          | rule<RoleTag, ReflexiveTransitiveClosureTag>(constructor(ReflexiveTransitiveClosureTag::keyword, operand))
                          | rule<RoleTag, RestrictionTag>(constructor(RestrictionTag::keyword, operand > operand))
                          | rule<RoleTag, IdentityTag>(constructor(IdentityTag::keyword, operand));

BOOST_SPIRIT_DEFINE(concept_, role)

}  // namespace runir::kr::description_logic::parser::rules

#endif
