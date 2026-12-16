// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_PARSER_PARSER_DEF_HPP_
#define RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_PARSER_PARSER_DEF_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/grammar/ast/ast_adapted.hpp"
#include "kr/description_logic/syntax/grammar/parser/parsers.hpp"

#include <boost/spirit/home/x3/support/traits/is_parser.hpp>
#include <string>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::description_logic::grammar::parser
{

using boost::spirit::x3::eoi;
using boost::spirit::x3::lexeme;
using boost::spirit::x3::lit;
using boost::spirit::x3::raw;
using boost::spirit::x3::ascii::alnum;
using boost::spirit::x3::ascii::alpha;
using boost::spirit::x3::ascii::char_;
using boost::spirit::x3::ascii::digit;
using ygg::diagnostics::context;
using ygg::diagnostics::keyword;

template<runir::kr::description_logic::ValueCategoryTag Category, typename Tag>
inline constexpr bool has_ast_constructor_tag_v = boost::mp11::mp_set_contains<runir::kr::description_logic::grammar::ast::AstConstructorTagsT<Category>, Tag>::value;

template<bool Enabled, typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
constexpr auto maybe(const Parser& parser)
{
    if constexpr (Enabled)
        return parser;
    else
        return boost::spirit::x3::eps(false);
}

constexpr predicate_name_type predicate_name = "predicate name";
constexpr object_name_type object_name = "object name";
constexpr identifier_type identifier = "identifier";
constexpr feature_name_type feature_name = "feature name";
constexpr numeric_reference_type numeric_reference = "numeric_reference";

constexpr auto predicate_name_def = boost::spirit::x3::rule<PredicateNameTextClass, std::string> { "predicate_name_text" } =
    raw[lexeme[((&alpha >> +(alnum | char_('-') | char_('_'))) | boost::spirit::x3::repeat(1)[char_('=')])]];
constexpr auto object_name_def = boost::spirit::x3::rule<ObjectNameTextClass, std::string> { "object_name_text" } =
    raw[lexeme[&alpha >> +(alnum | char_('-') | char_('_'))]];
constexpr auto identifier_def = boost::spirit::x3::rule<IdentifierTextClass, std::string> { "identifier_text" } =
    raw[lexeme[(alpha | char_('_')) >> *(alnum | char_('-') | char_('_'))]];
constexpr auto unsigned_integer = boost::spirit::x3::rule<class UnsignedInteger, unsigned int> { "unsigned integer" } = boost::spirit::x3::uint_;
constexpr auto numeric_reference_def = boost::spirit::x3::rule<NumericReferenceTextClass, ygg::uint_t> { "numeric_reference_value" } = unsigned_integer;

// A bare feature name. The prefixes of constructor keywords and nonterminals (c_, r_, b_, n_, q_) are reserved, so that
// a constructor without parentheses still fails here and backtracks.
constexpr auto feature_name_def = boost::spirit::x3::rule<FeatureNameTextClass, std::string> { "feature_name_text" } =
    raw[lexeme[!((lit('c') | lit('r') | lit('b') | lit('n') | lit('q')) >> lit('_')) >> (alpha | char_('_')) >> *(alnum | char_('-') | char_('_'))]];

BOOST_SPIRIT_DEFINE(predicate_name, object_name, identifier, feature_name, numeric_reference)

template<runir::kr::description_logic::ValueCategoryTag Category>
constexpr auto argument_reference_parser()
{ return argument_reference_type<Category> { "argument_reference" } = numeric_reference | identifier; }

template<runir::kr::description_logic::ValueCategoryTag Category>
constexpr auto register_reference_parser()
{ return register_reference_type<Category> { "register_reference" } = numeric_reference | identifier; }

constexpr auto predicate_name_string_parser()
{
    return boost::spirit::x3::rule<class QuotedPredicateName, runir::kr::description_logic::grammar::ast::Identifier> { "quoted predicate name" } =
               lexeme[context("quoted predicate name")[lit('"') > predicate_name > lit('"')]];
}

constexpr auto object_name_string_parser()
{
    return boost::spirit::x3::rule<class QuotedObjectName, runir::kr::description_logic::grammar::ast::Identifier> { "quoted object name" } =
               lexeme[context("quoted object name")[lit('"') > object_name > lit('"')]];
}

constexpr auto object_names_parser()
{
    return boost::spirit::x3::rule<class ObjectNamesClass, urd::Store<urd::sequence<runir::kr::description_logic::grammar::ast::Identifier>>> { "object names" } =
               +object_name_string_parser();
}

constexpr auto query_columns_parser()
{
    return boost::spirit::x3::rule<class QueryColumnsClass, urd::Store<urd::sequence<runir::kr::description_logic::grammar::ast::Identifier>>> { "query columns" } =
               lit("(") > *identifier > lit(")");
}

constexpr auto true_string_parser() { return keyword(runir::kr::propositional::TrueTag::keyword) >> boost::spirit::x3::attr(true); }

constexpr auto false_string_parser() { return keyword(runir::kr::propositional::FalseTag::keyword) >> boost::spirit::x3::attr(false); }

constexpr auto bool_string_parser()
{ return boost::spirit::x3::rule<class BooleanValue, bool> { "true or false" } = boost::spirit::x3::lexeme[true_string_parser() | false_string_parser()]; }

template<typename Choice>
    requires boost::spirit::x3::traits::is_parser<Choice>::value && requires { typename Choice::attribute_type; }
constexpr auto derivation_choices_parser(const Choice& choice)
{
    const auto choices =
        boost::spirit::x3::rule<class DerivationChoiceList, urd::Store<urd::sequence<typename Choice::attribute_type>>> { "constructor alternatives" } =
            choice % keyword("or");
    return boost::spirit::x3::rule<class DerivationChoices, urd::Store<urd::sequence<typename Choice::attribute_type>>> { "constructor or alternatives" } =
               boost::spirit::x3::repeat(1)[choice] | (lit("(") > choices > lit(")"));
}

template<typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
constexpr auto with_constructor_parentheses(const Parser& parser)
{ return lit("(") >> parser > lit(")"); }

template<typename Tag>
constexpr auto constructor_context(const char* rule_name)
{
    if constexpr (requires { Tag::keyword; })
        return context(Tag::keyword);
    else
        return context(rule_name);
}

template<runir::kr::description_logic::ValueCategoryTag Category>
constexpr auto non_terminal_string_parser()
{
    const auto parser = []
    {
        if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
            return lexeme[lit("c_") >> +digit];
        else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
            return lexeme[lit("r_") >> +digit];
        else if constexpr (std::same_as<Category, runir::kr::description_logic::BooleanTag>)
            return lexeme[lit("b_") >> +digit];
        else
            return lexeme[lit("n_") >> +digit];
    }();
    return boost::spirit::x3::rule<NonTerminalNameClass<Category>, runir::kr::description_logic::grammar::ast::Identifier> { "non_terminal_name" } =
               (boost::spirit::x3::rule<NonTerminalNameTextClass<Category>, std::string> { "non_terminal_name_text" } = raw[parser]);
}

template<typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
constexpr auto constructor_alternatives(const Parser& parser)
{ return parser; }

/// Appends per constructor rule, in order, the constructor where the AST has it.
template<typename Parser, runir::kr::description_logic::ValueCategoryTag Category, typename Tag, typename Dialect, typename... Rules>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
constexpr auto constructor_alternatives(const Parser& parser, const constructor_tag_type<Category, Tag, Dialect>& rule, const Rules&... rules)
{
    return constructor_alternatives(parser | maybe<has_ast_constructor_tag_v<Category, Tag>>(constructor_context<Tag>(rule.name)[rule]), rules...);
}

// The constructors of a category are tried in the order of their rules below: longer arity overloads first; their final operand
// remains backtrackable.
#define RUNIR_DEFINE_PARSER(prefix, Dialect)                                                                                                                   \
    constexpr query_atomic_state_type<Dialect> prefix##_query_atomic_state = "query_atomic_state";                                                             \
    constexpr query_atomic_goal_type<Dialect> prefix##_query_atomic_goal = "query_atomic_goal";                                                                \
    constexpr query_concept_type<Dialect> prefix##_query_concept = "query_concept";                                                                            \
    constexpr query_role_type<Dialect> prefix##_query_role = "query_role";                                                                                     \
    constexpr query_join_type<Dialect> prefix##_query_join = "query_join";                                                                                     \
    constexpr query_project_type<Dialect> prefix##_query_project = "query_project";                                                                            \
    constexpr query_rename_type<Dialect> prefix##_query_rename = "query_rename";                                                                               \
    constexpr query_select_equal_type<Dialect> prefix##_query_select_equal = "query_select_equal";                                                             \
    constexpr query_select_value_type<Dialect> prefix##_query_select_value = "query_select_value";                                                             \
    constexpr query_union_type<Dialect> prefix##_query_union = "query_union";                                                                                  \
    constexpr query_difference_type<Dialect> prefix##_query_difference = "query_difference";                                                                   \
    constexpr query_generic_join_type<Dialect> prefix##_query_generic_join = "query_generic_join";                                                             \
    constexpr query_empty_type<Dialect> prefix##_query_empty = "query_empty";                                                                                  \
    constexpr constructor_root_type<runir::kr::description_logic::ConceptTag, Dialect> prefix##_concept_root = "concept_root";                                                \
    constexpr constructor_root_type<runir::kr::description_logic::RoleTag, Dialect> prefix##_role_root = "role_root";                                                         \
    constexpr constructor_root_type<runir::kr::description_logic::BooleanTag, Dialect> prefix##_boolean_root = "boolean_root";                                                \
    constexpr constructor_root_type<runir::kr::description_logic::NumericalTag, Dialect> prefix##_numerical_root = "numerical_root";                                          \
    constexpr non_terminal_type<runir::kr::description_logic::ConceptTag, Dialect> prefix##_concept_non_terminal = "concept_non_terminal";                                    \
    constexpr choice_type<runir::kr::description_logic::ConceptTag, Dialect> prefix##_concept_choice = "concept_choice";                                                      \
    constexpr non_terminal_type<runir::kr::description_logic::RoleTag, Dialect> prefix##_role_non_terminal = "role_non_terminal";                                             \
    constexpr choice_type<runir::kr::description_logic::RoleTag, Dialect> prefix##_role_choice = "role_choice";                                                               \
    constexpr non_terminal_type<runir::kr::description_logic::BooleanTag, Dialect> prefix##_boolean_non_terminal = "boolean_non_terminal";                                    \
    constexpr choice_type<runir::kr::description_logic::BooleanTag, Dialect> prefix##_boolean_choice = "boolean_choice";                                                      \
    constexpr non_terminal_type<runir::kr::description_logic::NumericalTag, Dialect> prefix##_numerical_non_terminal = "numerical_non_terminal";                              \
    constexpr choice_type<runir::kr::description_logic::NumericalTag, Dialect> prefix##_numerical_choice = "numerical_choice";                                                \
    constexpr constructor_or_non_terminal_variant_type<Dialect> prefix##_constructor_or_non_terminal_variant = "constructor_or_non_terminal_variant";          \
    constexpr derivation_rule_type<runir::kr::description_logic::ConceptTag, Dialect> prefix##_concept_derivation_rule = "concept_derivation_rule";                           \
    constexpr derivation_rule_type<runir::kr::description_logic::RoleTag, Dialect> prefix##_role_derivation_rule = "role_derivation_rule";                                    \
    constexpr derivation_rule_type<runir::kr::description_logic::BooleanTag, Dialect> prefix##_boolean_derivation_rule = "boolean_derivation_rule";                           \
    constexpr derivation_rule_type<runir::kr::description_logic::NumericalTag, Dialect> prefix##_numerical_derivation_rule = "numerical_derivation_rule";                     \
    constexpr derivation_rule_variant_type<Dialect> prefix##_derivation_rule_variant = "derivation_rule_variant";                                              \
    constexpr grammar_body_type<Dialect> prefix##_grammar_body = "grammar_body";                                                                               \
    constexpr grammar_type<Dialect> prefix##_grammar = "grammar";                                                                                              \
    constexpr grammar_root_type<Dialect> prefix##_grammar_root = "grammar_root";                                                                               \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::relational::expression::ProjectTag, Dialect> prefix##_concept_project = "concept_project";                \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::BotTag, Dialect> prefix##_concept_bot = "concept_bot";                            \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::TopTag, Dialect> prefix##_concept_top = "concept_top";                            \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptAtomicStateSyntaxTag, Dialect> prefix##_concept_atomic_state =             \
        "concept_atomic_state";                                                                                                                                \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptAtomicGoalSyntaxTag, Dialect> prefix##_concept_atomic_goal =               \
        "concept_atomic_goal";                                                                                                                                 \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptIntersectionSyntaxTag, Dialect> prefix##_concept_intersection =            \
        "concept_intersection";                                                                                                                                \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ConceptUnionSyntaxTag, Dialect> prefix##_concept_union = "concept_union";         \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::NegationTag, Dialect> prefix##_concept_negation = "concept_negation";             \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ValueRestrictionTag, Dialect> prefix##_concept_value_restriction =                \
        "concept_value_restriction";                                                                                                                           \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ExistentialQuantificationTag, Dialect>                                            \
        prefix##_concept_existential_quantification = "concept_existential_quantification";                                                                    \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag, Dialect>                                    \
        prefix##_concept_qualified_at_least_number_restriction = "concept_qualified_at_least_number_restriction";                                              \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag, Dialect>                                     \
        prefix##_concept_qualified_at_most_number_restriction = "concept_qualified_at_most_number_restriction";                                                \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::QualifiedExactNumberRestrictionTag, Dialect>                                      \
        prefix##_concept_qualified_exact_number_restriction = "concept_qualified_exact_number_restriction";                                                    \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AtLeastNumberRestrictionTag, Dialect>                                             \
        prefix##_concept_at_least_number_restriction = "concept_at_least_number_restriction";                                                                  \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AtMostNumberRestrictionTag, Dialect>                                              \
        prefix##_concept_at_most_number_restriction = "concept_at_most_number_restriction";                                                                    \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ExactNumberRestrictionTag, Dialect> prefix##_concept_exact_number_restriction =   \
        "concept_exact_number_restriction";                                                                                                                    \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RoleValueMapTag, Dialect> prefix##_concept_role_value_map =                       \
        "concept_role_value_map";                                                                                                                              \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::AgreementTag, Dialect> prefix##_concept_agreement = "concept_agreement";          \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RoleFillersTag, Dialect> prefix##_concept_role_fillers = "concept_role_fillers";  \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::OneOfTag, Dialect> prefix##_concept_one_of = "concept_one_of";                    \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::NominalTag, Dialect> prefix##_concept_nominal = "concept_nominal";                \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::RegisterSyntaxTag, Dialect> prefix##_concept_register = "concept_register";             \
    constexpr constructor_tag_type<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::ConceptTag>, Dialect> prefix##_concept_argument =      \
        "concept_argument";                                                                                                                                    \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::relational::expression::ProjectTag, Dialect> prefix##_role_project = "role_project";                         \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::UniversalTag, Dialect> prefix##_role_universal = "role_universal";                   \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleAtomicStateSyntaxTag, Dialect> prefix##_role_atomic_state = "role_atomic_state"; \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleAtomicGoalSyntaxTag, Dialect> prefix##_role_atomic_goal = "role_atomic_goal";    \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleIntersectionSyntaxTag, Dialect> prefix##_role_intersection =                     \
        "role_intersection";                                                                                                                                   \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RoleUnionSyntaxTag, Dialect> prefix##_role_union = "role_union";                     \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::ComplementTag, Dialect> prefix##_role_complement = "role_complement";                \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::InverseTag, Dialect> prefix##_role_inverse = "role_inverse";                         \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::CompositionTag, Dialect> prefix##_role_composition = "role_composition";             \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::TransitiveClosureTag, Dialect> prefix##_role_transitive_closure =                    \
        "role_transitive_closure";                                                                                                                             \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::ReflexiveTransitiveClosureTag, Dialect> prefix##_role_reflexive_transitive_closure = \
        "role_reflexive_transitive_closure";                                                                                                                   \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RestrictionTag, Dialect> prefix##_role_restriction = "role_restriction";             \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::IdentityTag, Dialect> prefix##_role_identity = "role_identity";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::RegisterSyntaxTag, Dialect> prefix##_role_register = "role_register";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::RoleTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::RoleTag>, Dialect> prefix##_role_argument =               \
        "role_argument";                                                                                                                                       \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::propositional::AtomicStateSyntaxTag, Dialect> prefix##_boolean_atomic_state =             \
        "boolean_atomic_state";                                                                                                                                \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::propositional::AtomicGoalSyntaxTag, Dialect> prefix##_boolean_atomic_goal =               \
        "boolean_atomic_goal";                                                                                                                                 \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::measures::NonemptyTag, Dialect> prefix##_boolean_nonempty = "boolean_nonempty";             \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::propositional::BooleanEqTag, Dialect> prefix##_boolean_eq = "boolean_eq";                        \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::propositional::BooleanNeTag, Dialect> prefix##_boolean_neq = "boolean_neq";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalEqTag, Dialect> prefix##_numerical_eq = "numerical_eq";                  \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalNeTag, Dialect> prefix##_numerical_neq = "numerical_neq";                \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalLtTag, Dialect> prefix##_numerical_lt = "numerical_lt";                  \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalLeTag, Dialect> prefix##_numerical_le = "numerical_le";                  \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalGtTag, Dialect> prefix##_numerical_gt = "numerical_gt";                  \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::arithmetic::NumericalGeTag, Dialect> prefix##_numerical_ge = "numerical_ge";                  \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::propositional::BooleanConstantTag, Dialect> prefix##_boolean_constant = "boolean_constant";      \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::propositional::AndTag, Dialect> prefix##_boolean_and = "boolean_and";                            \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::propositional::OrTag, Dialect> prefix##_boolean_or = "boolean_or";                               \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::propositional::NotTag, Dialect> prefix##_boolean_not = "boolean_not";                            \
    constexpr constructor_tag_type<runir::kr::description_logic::BooleanTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::BooleanTag>, Dialect> prefix##_boolean_argument =      \
        "boolean_argument";                                                                                                                                    \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::measures::CountTag, Dialect> prefix##_numerical_count = "numerical_count";                \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::NumericalConstantTag, Dialect> prefix##_numerical_constant =                    \
        "numerical_constant";                                                                                                                                  \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::AddTag, Dialect> prefix##_numerical_add = "numerical_add";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::SubTag, Dialect> prefix##_numerical_sub = "numerical_sub";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::MulTag, Dialect> prefix##_numerical_mul = "numerical_mul";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::DivTag, Dialect> prefix##_numerical_div = "numerical_div";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::MinTag, Dialect> prefix##_numerical_min = "numerical_min";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::arithmetic::MaxTag, Dialect> prefix##_numerical_max = "numerical_max";                      \
    constexpr constructor_tag_type<runir::kr::description_logic::NumericalTag, runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::NumericalTag>, Dialect>                              \
        prefix##_numerical_argument = "numerical_argument";                                                                                                    \
    constexpr auto prefix##_concept_def = constructor_alternatives(boost::spirit::x3::eps(false),                                                              \
                                                                   prefix##_concept_project,                                                                   \
                                                                   prefix##_concept_bot,                                                                       \
                                                                   prefix##_concept_top,                                                                       \
                                                                   prefix##_concept_atomic_state,                                                              \
                                                                   prefix##_concept_atomic_goal,                                                               \
                                                                   prefix##_concept_intersection,                                                              \
                                                                   prefix##_concept_union,                                                                     \
                                                                   prefix##_concept_negation,                                                                  \
                                                                   prefix##_concept_value_restriction,                                                         \
                                                                   prefix##_concept_existential_quantification,                                                \
                                                                   prefix##_concept_qualified_at_least_number_restriction,                                     \
                                                                   prefix##_concept_qualified_at_most_number_restriction,                                      \
                                                                   prefix##_concept_qualified_exact_number_restriction,                                        \
                                                                   prefix##_concept_at_least_number_restriction,                                               \
                                                                   prefix##_concept_at_most_number_restriction,                                                \
                                                                   prefix##_concept_exact_number_restriction,                                                  \
                                                                   prefix##_concept_role_value_map,                                                            \
                                                                   prefix##_concept_agreement,                                                                 \
                                                                   prefix##_concept_role_fillers,                                                              \
                                                                   prefix##_concept_one_of,                                                                    \
                                                                   prefix##_concept_nominal,                                                                   \
                                                                   prefix##_concept_register,                                                                  \
                                                                   prefix##_concept_argument);                                                                 \
    constexpr auto prefix##_concept_root_def = context("concept expression")[prefix##_concept > eoi];                                                          \
    constexpr auto prefix##_concept_non_terminal_def = non_terminal_string_parser<runir::kr::description_logic::ConceptTag>();                                                \
    constexpr auto prefix##_concept_choice_def = prefix##_concept_non_terminal | feature_name | prefix##_concept;                                              \
    constexpr auto prefix##_role_def = constructor_alternatives(boost::spirit::x3::eps(false),                                                                 \
                                                                prefix##_role_project,                                                                         \
                                                                prefix##_role_universal,                                                                       \
                                                                prefix##_role_atomic_state,                                                                    \
                                                                prefix##_role_atomic_goal,                                                                     \
                                                                prefix##_role_intersection,                                                                    \
                                                                prefix##_role_union,                                                                           \
                                                                prefix##_role_complement,                                                                      \
                                                                prefix##_role_inverse,                                                                         \
                                                                prefix##_role_composition,                                                                     \
                                                                prefix##_role_transitive_closure,                                                              \
                                                                prefix##_role_reflexive_transitive_closure,                                                    \
                                                                prefix##_role_restriction,                                                                     \
                                                                prefix##_role_identity,                                                                        \
                                                                prefix##_role_register,                                                                        \
                                                                prefix##_role_argument);                                                                       \
    constexpr auto prefix##_role_root_def = context("role expression")[prefix##_role > eoi];                                                                   \
    constexpr auto prefix##_role_non_terminal_def = non_terminal_string_parser<runir::kr::description_logic::RoleTag>();                                                      \
    constexpr auto prefix##_role_choice_def = prefix##_role_non_terminal | feature_name | prefix##_role;                                                       \
    constexpr auto prefix##_constructor_or_non_terminal_variant_def = prefix##_concept_choice | prefix##_role_choice | prefix##_query;                         \
    constexpr auto prefix##_boolean_def = constructor_alternatives(boost::spirit::x3::eps(false),                                                              \
                                                                   prefix##_boolean_atomic_state,                                                              \
                                                                   prefix##_boolean_atomic_goal,                                                               \
                                                                   prefix##_boolean_nonempty,                                                                  \
                                                                   prefix##_boolean_eq,                                                                        \
                                                                   prefix##_boolean_neq,                                                                       \
                                                                   prefix##_numerical_eq,                                                                      \
                                                                   prefix##_numerical_neq,                                                                     \
                                                                   prefix##_numerical_lt,                                                                      \
                                                                   prefix##_numerical_le,                                                                      \
                                                                   prefix##_numerical_gt,                                                                      \
                                                                   prefix##_numerical_ge,                                                                      \
                                                                   prefix##_boolean_constant,                                                                  \
                                                                   prefix##_boolean_and,                                                                       \
                                                                   prefix##_boolean_or,                                                                        \
                                                                   prefix##_boolean_not,                                                                       \
                                                                   prefix##_boolean_argument);                                                                 \
    constexpr auto prefix##_boolean_root_def = context("boolean expression")[prefix##_boolean > eoi];                                                          \
    constexpr auto prefix##_boolean_non_terminal_def = non_terminal_string_parser<runir::kr::description_logic::BooleanTag>();                                                \
    constexpr auto prefix##_boolean_choice_def = prefix##_boolean_non_terminal | feature_name | prefix##_boolean;                                              \
    constexpr auto prefix##_numerical_def = constructor_alternatives(boost::spirit::x3::eps(false),                                                            \
                                                                     prefix##_numerical_count,                                                                 \
                                                                     prefix##_numerical_constant,                                                              \
                                                                     prefix##_numerical_add,                                                                   \
                                                                     prefix##_numerical_sub,                                                                   \
                                                                     prefix##_numerical_mul,                                                                   \
                                                                     prefix##_numerical_div,                                                                   \
                                                                     prefix##_numerical_min,                                                                   \
                                                                     prefix##_numerical_max,                                                                   \
                                                                     prefix##_numerical_argument);                                                             \
    constexpr auto prefix##_numerical_root_def = context("numerical expression")[prefix##_numerical > eoi];                                                    \
    constexpr auto prefix##_numerical_non_terminal_def = non_terminal_string_parser<runir::kr::description_logic::NumericalTag>();                                            \
    constexpr auto prefix##_numerical_choice_def = prefix##_numerical_non_terminal | feature_name | prefix##_numerical;                                        \
    constexpr auto prefix##_query_atomic_state_def =                                                                                                           \
        with_constructor_parentheses(keyword("q_atomic_state") > predicate_name_string_parser() > query_columns_parser());                                     \
    constexpr auto prefix##_query_atomic_goal_def =                                                                                                            \
        with_constructor_parentheses(keyword("q_atomic_goal") > predicate_name_string_parser() > bool_string_parser() > query_columns_parser());               \
    constexpr auto prefix##_query_concept_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryConceptTag::keyword) > boost::spirit::x3::repeat(1)[identifier] > prefix##_concept_choice);   \
    constexpr auto prefix##_query_role_def =                                                                                                                   \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryRoleTag::keyword) > query_columns_parser() > prefix##_role_choice);                           \
    constexpr auto prefix##_query_join_def = with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryJoinTag::keyword) > prefix##_query > prefix##_query);    \
    constexpr auto prefix##_query_project_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryProjectTag::keyword) > query_columns_parser() > prefix##_query);                              \
    constexpr auto prefix##_query_rename_def =                                                                                                                 \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryRenameTag::keyword) > query_columns_parser() > prefix##_query);                               \
    constexpr auto prefix##_query_select_equal_def =                                                                                                           \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::QuerySelectEqualTag::keyword) > identifier > identifier > prefix##_query);                         \
    constexpr auto prefix##_query_select_value_def =                                                                                                           \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::QuerySelectValueTag::keyword) > identifier > object_name_string_parser() > prefix##_query);        \
    constexpr auto prefix##_query_union_def = with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryUnionTag::keyword) > prefix##_query > prefix##_query);  \
    constexpr auto prefix##_query_difference_def =                                                                                                             \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryDifferenceTag::keyword) > prefix##_query > prefix##_query);                                   \
    constexpr auto prefix##_query_generic_join_def =                                                                                                           \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryGenericJoinTag::keyword) > query_columns_parser() > query_columns_parser()                    \
                                     > boost::spirit::x3::repeat(2, boost::spirit::x3::inf)[prefix##_query]);                                                  \
    constexpr auto prefix##_query_empty_def = with_constructor_parentheses(keyword(runir::kr::relational::expression::QueryEmptyTag::keyword) > query_columns_parser());           \
    constexpr auto prefix##_concept_project_def =                                                                                                              \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::ConceptProjectSyntaxTag::keyword) > boost::spirit::x3::repeat(1)[identifier] > prefix##_query);    \
    constexpr auto prefix##_role_project_def =                                                                                                                 \
        with_constructor_parentheses(keyword(runir::kr::relational::expression::RoleProjectSyntaxTag::keyword) > boost::spirit::x3::repeat(2)[identifier] > prefix##_query);       \
    constexpr auto prefix##_query_def = prefix##_query_atomic_state | prefix##_query_atomic_goal | prefix##_query_concept | prefix##_query_role                \
                                        | prefix##_query_join | prefix##_query_project | prefix##_query_rename | prefix##_query_select_equal                   \
                                        | prefix##_query_select_value | prefix##_query_union | prefix##_query_difference | prefix##_query_generic_join         \
                                        | prefix##_query_empty;                                                                                           \
    BOOST_SPIRIT_DEFINE(prefix##_query_atomic_state,                                                                                                           \
                        prefix##_query_atomic_goal,                                                                                                            \
                        prefix##_query_concept,                                                                                                                \
                        prefix##_query_role,                                                                                                                   \
                        prefix##_query_join,                                                                                                                   \
                        prefix##_query_project,                                                                                                                \
                        prefix##_query_rename,                                                                                                                 \
                        prefix##_query_select_equal,                                                                                                           \
                        prefix##_query_select_value,                                                                                                           \
                        prefix##_query_union,                                                                                                                  \
                        prefix##_query_difference,                                                                                                             \
                        prefix##_query_generic_join,                                                                                                           \
                        prefix##_query_empty,                                                                                                                  \
                        prefix##_query,                                                                                                                        \
                        prefix##_concept_project,                                                                                                              \
                        prefix##_role_project)                                                                                                                 \
    constexpr auto prefix##_concept_bot_def =                                                                                                                  \
        with_constructor_parentheses(keyword(runir::kr::description_logic::BotTag::keyword) >> boost::spirit::x3::attr(runir::kr::description_logic::grammar::ast::ConceptBot {}));          \
    constexpr auto prefix##_concept_top_def =                                                                                                                  \
        with_constructor_parentheses(keyword(runir::kr::description_logic::TopTag::keyword) >> boost::spirit::x3::attr(runir::kr::description_logic::grammar::ast::ConceptTop {}));          \
    constexpr auto prefix##_concept_atomic_state_def =                                                                                                         \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ConceptAtomicStateSyntaxTag::keyword) > predicate_name_string_parser());                           \
    constexpr auto prefix##_concept_atomic_goal_def =                                                                                                          \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ConceptAtomicGoalSyntaxTag::keyword) > predicate_name_string_parser() > bool_string_parser());     \
    constexpr auto prefix##_concept_intersection_def =                                                                                                         \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ConceptIntersectionSyntaxTag::keyword) > prefix##_concept_choice > prefix##_concept_choice);       \
    constexpr auto prefix##_concept_union_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ConceptUnionSyntaxTag::keyword) > prefix##_concept_choice > prefix##_concept_choice);              \
    constexpr auto prefix##_concept_negation_def = with_constructor_parentheses(keyword(runir::kr::description_logic::NegationTag::keyword) > prefix##_concept_choice);       \
    constexpr auto prefix##_concept_value_restriction_def =                                                                                                    \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ValueRestrictionTag::keyword) > prefix##_role_choice > prefix##_concept_choice);                   \
    constexpr auto prefix##_concept_existential_quantification_def =                                                                                           \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ExistentialQuantificationTag::keyword) > prefix##_role_choice > prefix##_concept_choice);          \
    constexpr auto prefix##_concept_at_least_number_restriction_def =                                                                                          \
        with_constructor_parentheses(keyword(runir::kr::description_logic::AtLeastNumberRestrictionTag::keyword) > unsigned_integer > prefix##_role_choice);                  \
    constexpr auto prefix##_concept_at_most_number_restriction_def =                                                                                           \
        with_constructor_parentheses(keyword(runir::kr::description_logic::AtMostNumberRestrictionTag::keyword) > unsigned_integer > prefix##_role_choice);                   \
    constexpr auto prefix##_concept_exact_number_restriction_def =                                                                                             \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ExactNumberRestrictionTag::keyword) > unsigned_integer > prefix##_role_choice);                    \
    constexpr auto prefix##_concept_qualified_at_least_number_restriction_def = with_constructor_parentheses(                                                  \
        (keyword(runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag::keyword) > unsigned_integer > prefix##_role_choice) >> prefix##_concept_choice);         \
    constexpr auto prefix##_concept_qualified_at_most_number_restriction_def = with_constructor_parentheses(                                                   \
        (keyword(runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag::keyword) > unsigned_integer > prefix##_role_choice) >> prefix##_concept_choice);          \
    constexpr auto prefix##_concept_qualified_exact_number_restriction_def = with_constructor_parentheses(                                                     \
        (keyword(runir::kr::description_logic::QualifiedExactNumberRestrictionTag::keyword) > unsigned_integer > prefix##_role_choice) >> prefix##_concept_choice);           \
    constexpr auto prefix##_concept_role_value_map_def =                                                                                                       \
        with_constructor_parentheses(keyword(runir::kr::description_logic::RoleValueMapTag::keyword) > prefix##_role_choice > prefix##_role_choice);                          \
    constexpr auto prefix##_concept_agreement_def =                                                                                                            \
        with_constructor_parentheses(keyword(runir::kr::description_logic::AgreementTag::keyword) > prefix##_role_choice > prefix##_role_choice);                             \
    constexpr auto prefix##_concept_role_fillers_def =                                                                                                         \
        with_constructor_parentheses(keyword(runir::kr::description_logic::RoleFillersTag::keyword) > prefix##_role_choice > object_names_parser());                          \
    constexpr auto prefix##_concept_one_of_def = with_constructor_parentheses(keyword(runir::kr::description_logic::OneOfTag::keyword) > object_names_parser());              \
    constexpr auto prefix##_concept_nominal_def = with_constructor_parentheses(keyword(runir::kr::description_logic::NominalTag::keyword) > object_name_string_parser());     \
    constexpr auto prefix##_concept_register_def =                                                                                                             \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ConceptRegisterSyntaxTag::keyword) > register_reference_parser<runir::kr::description_logic::ConceptTag>());      \
    constexpr auto prefix##_concept_argument_def = with_constructor_parentheses(keyword(runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::ConceptTag>::keyword)        \
                                                                                > argument_reference_parser<runir::kr::description_logic::ConceptTag>());                     \
    constexpr auto prefix##_role_universal_def =                                                                                                               \
        with_constructor_parentheses(keyword(runir::kr::description_logic::UniversalTag::keyword) >> boost::spirit::x3::attr(runir::kr::description_logic::grammar::ast::RoleUniversal {})); \
    constexpr auto prefix##_role_atomic_state_def =                                                                                                            \
        with_constructor_parentheses(keyword(runir::kr::description_logic::RoleAtomicStateSyntaxTag::keyword) > predicate_name_string_parser());                              \
    constexpr auto prefix##_role_atomic_goal_def =                                                                                                             \
        with_constructor_parentheses(keyword(runir::kr::description_logic::RoleAtomicGoalSyntaxTag::keyword) > predicate_name_string_parser() > bool_string_parser());        \
    constexpr auto prefix##_role_intersection_def =                                                                                                            \
        with_constructor_parentheses(keyword(runir::kr::description_logic::RoleIntersectionSyntaxTag::keyword) > prefix##_role_choice > prefix##_role_choice);                \
    constexpr auto prefix##_role_union_def =                                                                                                                   \
        with_constructor_parentheses(keyword(runir::kr::description_logic::RoleUnionSyntaxTag::keyword) > prefix##_role_choice > prefix##_role_choice);                       \
    constexpr auto prefix##_role_complement_def = with_constructor_parentheses(keyword(runir::kr::description_logic::ComplementTag::keyword) > prefix##_role_choice);         \
    constexpr auto prefix##_role_inverse_def = with_constructor_parentheses(keyword(runir::kr::description_logic::InverseTag::keyword) > prefix##_role_choice);               \
    constexpr auto prefix##_role_composition_def =                                                                                                             \
        with_constructor_parentheses(keyword(runir::kr::description_logic::CompositionTag::keyword) > prefix##_role_choice > prefix##_role_choice);                           \
    constexpr auto prefix##_role_transitive_closure_def =                                                                                                      \
        with_constructor_parentheses(keyword(runir::kr::description_logic::TransitiveClosureTag::keyword) > prefix##_role_choice);                                            \
    constexpr auto prefix##_role_reflexive_transitive_closure_def =                                                                                            \
        with_constructor_parentheses(keyword(runir::kr::description_logic::ReflexiveTransitiveClosureTag::keyword) > prefix##_role_choice);                                   \
    constexpr auto prefix##_role_restriction_def =                                                                                                             \
        with_constructor_parentheses(keyword(runir::kr::description_logic::RestrictionTag::keyword) > prefix##_role_choice > prefix##_concept_choice);                        \
    constexpr auto prefix##_role_identity_def = with_constructor_parentheses(keyword(runir::kr::description_logic::IdentityTag::keyword) > prefix##_concept_choice);          \
    constexpr auto prefix##_role_register_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::description_logic::RoleRegisterSyntaxTag::keyword) > register_reference_parser<runir::kr::description_logic::RoleTag>());            \
    constexpr auto prefix##_role_argument_def = with_constructor_parentheses(keyword(runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::RoleTag>::keyword)              \
                                                                             > argument_reference_parser<runir::kr::description_logic::RoleTag>());                           \
    constexpr auto prefix##_boolean_atomic_state_def =                                                                                                         \
        with_constructor_parentheses(keyword(runir::kr::propositional::AtomicStateSyntaxTag::keyword) > predicate_name_string_parser() > bool_string_parser());    \
    constexpr auto prefix##_boolean_atomic_goal_def =                                                                                                          \
        with_constructor_parentheses(keyword(runir::kr::propositional::AtomicGoalSyntaxTag::keyword) > predicate_name_string_parser() > bool_string_parser());     \
    constexpr auto prefix##_boolean_nonempty_def =                                                                                                             \
        with_constructor_parentheses(keyword(runir::kr::measures::NonemptyTag::keyword) > prefix##_constructor_or_non_terminal_variant);                             \
    constexpr auto prefix##_boolean_eq_def =                                                                                                                   \
        with_constructor_parentheses(keyword(runir::kr::propositional::BooleanEqTag::keyword) > prefix##_boolean_choice > prefix##_boolean_choice);                       \
    constexpr auto prefix##_boolean_neq_def =                                                                                                                  \
        with_constructor_parentheses(keyword(runir::kr::propositional::BooleanNeTag::keyword) > prefix##_boolean_choice > prefix##_boolean_choice);                       \
    constexpr auto prefix##_numerical_eq_def =                                                                                                                 \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::NumericalEqTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                 \
    constexpr auto prefix##_numerical_neq_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::NumericalNeTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                 \
    constexpr auto prefix##_numerical_lt_def =                                                                                                                 \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::NumericalLtTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                 \
    constexpr auto prefix##_numerical_le_def =                                                                                                                 \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::NumericalLeTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                 \
    constexpr auto prefix##_numerical_gt_def =                                                                                                                 \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::NumericalGtTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                 \
    constexpr auto prefix##_numerical_ge_def =                                                                                                                 \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::NumericalGeTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                 \
    constexpr auto prefix##_boolean_constant_def = with_constructor_parentheses(keyword(runir::kr::propositional::BooleanConstantTag::keyword) > bool_string_parser());   \
    constexpr auto prefix##_boolean_and_def =                                                                                                                  \
        with_constructor_parentheses(keyword(runir::kr::propositional::AndTag::keyword) > prefix##_boolean_choice > prefix##_boolean_choice);                             \
    constexpr auto prefix##_boolean_or_def =                                                                                                                   \
        with_constructor_parentheses(keyword(runir::kr::propositional::OrTag::keyword) > prefix##_boolean_choice > prefix##_boolean_choice);                              \
    constexpr auto prefix##_boolean_not_def = with_constructor_parentheses(keyword(runir::kr::propositional::NotTag::keyword) > prefix##_boolean_choice);                 \
    constexpr auto prefix##_boolean_argument_def = with_constructor_parentheses(keyword(runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::BooleanTag>::keyword)        \
                                                                                > argument_reference_parser<runir::kr::description_logic::BooleanTag>());                     \
    constexpr auto prefix##_numerical_count_def =                                                                                                              \
        with_constructor_parentheses(keyword(runir::kr::measures::CountTag::keyword) > prefix##_constructor_or_non_terminal_variant);                                \
    constexpr auto prefix##_numerical_constant_def = with_constructor_parentheses(keyword(runir::kr::arithmetic::NumericalConstantTag::keyword) > unsigned_integer);   \
    constexpr auto prefix##_numerical_add_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::AddTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                         \
    constexpr auto prefix##_numerical_sub_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::SubTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                         \
    constexpr auto prefix##_numerical_mul_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::MulTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                         \
    constexpr auto prefix##_numerical_div_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::DivTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                         \
    constexpr auto prefix##_numerical_min_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::MinTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                         \
    constexpr auto prefix##_numerical_max_def =                                                                                                                \
        with_constructor_parentheses(keyword(runir::kr::arithmetic::MaxTag::keyword) > prefix##_numerical_choice > prefix##_numerical_choice);                         \
    constexpr auto prefix##_numerical_argument_def = with_constructor_parentheses(keyword(runir::kr::description_logic::ArgumentSyntaxTag<runir::kr::description_logic::NumericalTag>::keyword)    \
                                                                                  > argument_reference_parser<runir::kr::description_logic::NumericalTag>());                 \
    constexpr auto prefix##_concept_derivation_rule_def =                                                                                                      \
        context("concept derivation")[(lit("(") >> prefix##_concept_non_terminal) > derivation_choices_parser(prefix##_concept_choice) > lit(")")];            \
    constexpr auto prefix##_role_derivation_rule_def =                                                                                                         \
        context("role derivation")[(lit("(") >> prefix##_role_non_terminal) > derivation_choices_parser(prefix##_role_choice) > lit(")")];                     \
    constexpr auto prefix##_boolean_derivation_rule_def =                                                                                                      \
        context("boolean derivation")[(lit("(") >> prefix##_boolean_non_terminal) > derivation_choices_parser(prefix##_boolean_choice) > lit(")")];            \
    constexpr auto prefix##_numerical_derivation_rule_def =                                                                                                    \
        context("numerical derivation")[(lit("(") >> prefix##_numerical_non_terminal) > derivation_choices_parser(prefix##_numerical_choice) > lit(")")];      \
    constexpr auto prefix##_derivation_rule_variant_def =                                                                                                      \
        prefix##_concept_derivation_rule | prefix##_role_derivation_rule | prefix##_boolean_derivation_rule | prefix##_numerical_derivation_rule;              \
    constexpr auto prefix##_grammar_body_def = *prefix##_derivation_rule_variant;                                                                              \
    constexpr auto prefix##_grammar_def = context("DL grammar")[lit("(") > prefix##_grammar_body > lit(")")];                                                  \
    constexpr auto prefix##_grammar_root_def = context("DL grammar")[prefix##_grammar > eoi];                                                                  \
    BOOST_SPIRIT_DEFINE(prefix##_concept,                                                                                                                      \
                        prefix##_concept_root,                                                                                                                 \
                        prefix##_role,                                                                                                                         \
                        prefix##_role_root,                                                                                                                    \
                        prefix##_boolean,                                                                                                                      \
                        prefix##_boolean_root,                                                                                                                 \
                        prefix##_numerical,                                                                                                                    \
                        prefix##_numerical_root,                                                                                                               \
                        prefix##_concept_non_terminal,                                                                                                         \
                        prefix##_concept_choice,                                                                                                               \
                        prefix##_role_non_terminal,                                                                                                            \
                        prefix##_role_choice,                                                                                                                  \
                        prefix##_boolean_non_terminal,                                                                                                         \
                        prefix##_boolean_choice,                                                                                                               \
                        prefix##_numerical_non_terminal,                                                                                                       \
                        prefix##_numerical_choice,                                                                                                             \
                        prefix##_constructor_or_non_terminal_variant,                                                                                          \
                        prefix##_concept_derivation_rule,                                                                                                      \
                        prefix##_role_derivation_rule,                                                                                                         \
                        prefix##_boolean_derivation_rule,                                                                                                      \
                        prefix##_numerical_derivation_rule,                                                                                                    \
                        prefix##_derivation_rule_variant,                                                                                                      \
                        prefix##_grammar_body,                                                                                                                 \
                        prefix##_grammar,                                                                                                                      \
                        prefix##_grammar_root)                                                                                                                 \
    BOOST_SPIRIT_DEFINE(prefix##_concept_bot,                                                                                                                  \
                        prefix##_concept_top,                                                                                                                  \
                        prefix##_concept_atomic_state,                                                                                                         \
                        prefix##_concept_atomic_goal,                                                                                                          \
                        prefix##_concept_intersection,                                                                                                         \
                        prefix##_concept_union,                                                                                                                \
                        prefix##_concept_negation,                                                                                                             \
                        prefix##_concept_value_restriction,                                                                                                    \
                        prefix##_concept_existential_quantification,                                                                                           \
                        prefix##_concept_at_least_number_restriction,                                                                                          \
                        prefix##_concept_at_most_number_restriction,                                                                                           \
                        prefix##_concept_exact_number_restriction,                                                                                             \
                        prefix##_concept_qualified_at_least_number_restriction,                                                                                \
                        prefix##_concept_qualified_at_most_number_restriction,                                                                                 \
                        prefix##_concept_qualified_exact_number_restriction,                                                                                   \
                        prefix##_concept_role_value_map,                                                                                                       \
                        prefix##_concept_agreement,                                                                                                            \
                        prefix##_concept_role_fillers,                                                                                                         \
                        prefix##_concept_one_of,                                                                                                               \
                        prefix##_concept_nominal,                                                                                                              \
                        prefix##_concept_register,                                                                                                             \
                        prefix##_concept_argument)                                                                                                             \
    BOOST_SPIRIT_DEFINE(prefix##_role_universal,                                                                                                               \
                        prefix##_role_atomic_state,                                                                                                            \
                        prefix##_role_atomic_goal,                                                                                                             \
                        prefix##_role_intersection,                                                                                                            \
                        prefix##_role_union,                                                                                                                   \
                        prefix##_role_complement,                                                                                                              \
                        prefix##_role_inverse,                                                                                                                 \
                        prefix##_role_composition,                                                                                                             \
                        prefix##_role_transitive_closure,                                                                                                      \
                        prefix##_role_reflexive_transitive_closure,                                                                                            \
                        prefix##_role_restriction,                                                                                                             \
                        prefix##_role_identity,                                                                                                                \
                        prefix##_role_register,                                                                                                                \
                        prefix##_role_argument)                                                                                                                \
    BOOST_SPIRIT_DEFINE(prefix##_boolean_atomic_state,                                                                                                         \
                        prefix##_boolean_atomic_goal,                                                                                                          \
                        prefix##_boolean_nonempty,                                                                                                             \
                        prefix##_boolean_eq,                                                                                                                   \
                        prefix##_boolean_neq,                                                                                                                  \
                        prefix##_numerical_eq,                                                                                                                 \
                        prefix##_numerical_neq,                                                                                                                \
                        prefix##_numerical_lt,                                                                                                                 \
                        prefix##_numerical_le,                                                                                                                 \
                        prefix##_numerical_gt,                                                                                                                 \
                        prefix##_numerical_ge,                                                                                                                 \
                        prefix##_boolean_constant,                                                                                                             \
                        prefix##_boolean_and,                                                                                                                  \
                        prefix##_boolean_or,                                                                                                                   \
                        prefix##_boolean_not,                                                                                                                  \
                        prefix##_boolean_argument)                                                                                                             \
    BOOST_SPIRIT_DEFINE(prefix##_numerical_count,                                                                                                              \
                        prefix##_numerical_constant,                                                                                                           \
                        prefix##_numerical_add,                                                                                                                \
                        prefix##_numerical_sub,                                                                                                                \
                        prefix##_numerical_mul,                                                                                                                \
                        prefix##_numerical_div,                                                                                                                \
                        prefix##_numerical_min,                                                                                                                \
                        prefix##_numerical_max,                                                                                                                \
                        prefix##_numerical_argument)

RUNIR_DEFINE_PARSER(description_logic, FullDialectTag)

#undef RUNIR_DEFINE_PARSER

}  // namespace runir::kr::description_logic::grammar::parser

#endif
