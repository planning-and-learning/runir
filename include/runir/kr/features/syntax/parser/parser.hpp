// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_PARSER_PARSER_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_PARSER_PARSER_HPP_

#include "runir/kr/features/syntax/ast/ast.hpp"

#include <boost/spirit/home/x3.hpp>
#include <boost/spirit/home/x3/support/traits/is_parser.hpp>
#include <boost/spirit/home/x3/support/utility/annotate_on_success.hpp>
#include <concepts>
#include <sstream>
#include <string>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/diagnostics/x3.hpp>

/// Parsing into the abstract syntax tree. The rules every language shares are here: names as written, and the
/// expression of each feature category (a feature name, or an expression of a language that produces the category),
/// which a language's constructor reads its operands with. Each language declares its own rules in
/// <language>/syntax/parser/parser.hpp, defines them in parser_def.hpp and instantiates them in its own source.
namespace runir::kr::features::parser
{
namespace rules
{
using iterator_type = ygg::diagnostics::StringIterator;
using context_type = ygg::diagnostics::StringParserContext;

struct IdentifierClass : boost::spirit::x3::annotate_on_success
{
};

struct PredicateNameClass : ygg::diagnostics::ErrorHandlerBase
{
};

struct ObjectNameClass : ygg::diagnostics::ErrorHandlerBase
{
};

/// The quoted names annotate nothing: the name inside is located without its quotes.
struct QuotedPredicateNameClass
{
};

struct QuotedObjectNameClass
{
};

template<FeatureTag Category>
struct FeatureNameClass : boost::spirit::x3::annotate_on_success
{
};

struct NumericReferenceClass : boost::spirit::x3::annotate_on_success
{
};

template<FeatureTag Category>
struct ExpressionClass : boost::spirit::x3::annotate_on_success
{
};

template<FeatureTag Category>
struct ExpressionRootClass : ygg::diagnostics::ErrorHandlerBase
{
};

using identifier_type = boost::spirit::x3::rule<IdentifierClass, ast::Identifier>;
using predicate_name_type = boost::spirit::x3::rule<PredicateNameClass, ast::Identifier>;
using object_name_type = boost::spirit::x3::rule<ObjectNameClass, ast::Identifier>;
/// A predicate or object name in double quotes.
using quoted_predicate_name_type = boost::spirit::x3::rule<QuotedPredicateNameClass, ast::Identifier>;
using quoted_object_name_type = boost::spirit::x3::rule<QuotedObjectNameClass, ast::Identifier>;
/// A reference to a named feature of Category: (:relation X), (:boolean X), (:numerical X).
template<FeatureTag Category>
using feature_name_type = boost::spirit::x3::rule<FeatureNameClass<Category>, ast::FeatureName>;
using numeric_reference_type = boost::spirit::x3::rule<NumericReferenceClass, ast::NumericReference>;

template<FeatureTag Category>
using expression_type = boost::spirit::x3::rule<ExpressionClass<Category>, ast::Expression<Category>>;

/// A whole description: an expression and the end of input.
template<FeatureTag Category>
using expression_root_type = boost::spirit::x3::rule<ExpressionRootClass<Category>, ast::Expression<Category>>;

using relation_expression_type = expression_type<RelationTag>;
using boolean_expression_type = expression_type<runir::kr::features::BooleanTag>;
using numerical_expression_type = expression_type<runir::kr::features::NumericalTag>;

BOOST_SPIRIT_DECLARE(identifier_type)
BOOST_SPIRIT_DECLARE(predicate_name_type)
BOOST_SPIRIT_DECLARE(object_name_type)
BOOST_SPIRIT_DECLARE(quoted_predicate_name_type)
BOOST_SPIRIT_DECLARE(quoted_object_name_type)
BOOST_SPIRIT_DECLARE(feature_name_type<RelationTag>)
BOOST_SPIRIT_DECLARE(feature_name_type<runir::kr::features::BooleanTag>)
BOOST_SPIRIT_DECLARE(feature_name_type<runir::kr::features::NumericalTag>)
BOOST_SPIRIT_DECLARE(numeric_reference_type)
BOOST_SPIRIT_DECLARE(relation_expression_type)
BOOST_SPIRIT_DECLARE(boolean_expression_type)
BOOST_SPIRIT_DECLARE(numerical_expression_type)
BOOST_SPIRIT_DECLARE(expression_root_type<RelationTag>)
BOOST_SPIRIT_DECLARE(expression_root_type<runir::kr::features::BooleanTag>)
BOOST_SPIRIT_DECLARE(expression_root_type<runir::kr::features::NumericalTag>)

/// The rules other languages' rules embed; X3 parses a rule with the definition of its type, which the declarations
/// above make visible.
inline constexpr identifier_type identifier = "identifier";
inline constexpr predicate_name_type predicate_name = "predicate name";
inline constexpr object_name_type object_name = "object name";
inline constexpr quoted_predicate_name_type predicate_name_string = "quoted predicate name";
inline constexpr quoted_object_name_type object_name_string = "quoted object name";
template<FeatureTag Category>
inline constexpr feature_name_type<Category> feature_name = "feature name";
inline constexpr numeric_reference_type numeric_reference = "numeric_reference";
inline constexpr relation_expression_type relation_expression = "relation expression";
inline constexpr boolean_expression_type boolean_expression = "boolean expression";
inline constexpr numerical_expression_type numerical_expression = "numerical expression";

template<FeatureTag Category>
inline constexpr expression_root_type<Category> expression_root = "expression_root";

using boost::spirit::x3::eoi;
using boost::spirit::x3::lexeme;
using boost::spirit::x3::lit;
using ygg::diagnostics::context;
using ygg::diagnostics::keyword;

/// Compositions of the rules above that the languages' constructors share.
inline constexpr auto unsigned_integer = boost::spirit::x3::rule<class UnsignedIntegerClass, unsigned int> { "unsigned integer" } = boost::spirit::x3::uint_;

inline constexpr auto object_names = boost::spirit::x3::rule<class ObjectNamesClass, urd::Store<urd::sequence<ast::Identifier>>> { "object names" } =
    +object_name_string;

inline constexpr auto columns = boost::spirit::x3::rule<class ColumnsClass, urd::Store<urd::sequence<ast::Identifier>>> { "query columns" } = lit("(")
                                                                                                                                              > *identifier
                                                                                                                                              > lit(")");

inline constexpr auto truth_value = boost::spirit::x3::rule<class TruthValueClass, bool> { "true or false" } =
    lexeme[(keyword("true") >> boost::spirit::x3::attr(true)) | (keyword("false") >> boost::spirit::x3::attr(false))];

/// `(keyword operands...)`, located at the keyword for diagnostics.
template<typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
constexpr auto constructor(const char* keyword_, const Parser& operands)
{ return context(keyword_)[lit("(") >> (keyword(keyword_) > operands) > lit(")")]; }
}

/// Parses all of `description` with `parser` into `result`; a failure throws the handler's diagnostic.
template<std::default_initializable Ast, typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
void parse_description(const std::string& description,
                       const Parser& parser,
                       Ast& result,
                       ygg::diagnostics::StringErrorHandler& error_handler,
                       const char* fallback_message)
{
    auto first = description.cbegin();
    if (!ygg::diagnostics::parse_full(first, description.cend(), parser, result, error_handler))
        throw ygg::diagnostics::DiagnosticContext::parse_error(error_handler, fallback_message, first);
}

template<std::default_initializable Ast, typename Parser>
    requires boost::spirit::x3::traits::is_parser<Parser>::value
Ast parse_description(const std::string& description, const Parser& parser, const char* fallback_message)
{
    auto errors = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(description.cbegin(), description.cend(), errors);
    auto result = Ast {};
    parse_description(description, parser, result, error_handler, fallback_message);
    return result;
}

/// Parses an expression of Category into its abstract syntax tree.
template<FeatureTag Category>
void parse_ast(const std::string& description, ast::Expression<Category>& result, ygg::diagnostics::StringErrorHandler& error_handler)
{ parse_description(description, rules::expression_root<Category>, result, error_handler, "Failed to parse the expression."); }

template<FeatureTag Category>
ast::Expression<Category> parse_ast(const std::string& description)
{ return parse_description<ast::Expression<Category>>(description, rules::expression_root<Category>, "Failed to parse the expression."); }

}  // namespace runir::kr::features::parser

#endif
