// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/classifier/syntax/parser/parser_def.hpp"

namespace runir::kr::classifier::parser::rules
{

BOOST_SPIRIT_INSTANTIATE(boolean_feature_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(positive_literal_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(negative_literal_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(literal_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(conjunction_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(disjunction_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(classifier_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(classifier_root_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)

}  // namespace runir::kr::classifier::parser::rules

namespace runir::kr::classifier::parser
{

rules::classifier_root_type const& classifier_root() { return rules::classifier_root; }

ast::Classifier parse_classifier_ast(const std::string& description)
{ return runir::kr::features::parser::parse_description<ast::Classifier>(description, classifier_root(), "Failed to parse DL classifier description."); }

}  // namespace runir::kr::classifier::parser
