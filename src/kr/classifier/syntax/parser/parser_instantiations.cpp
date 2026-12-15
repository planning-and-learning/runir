// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/classifier/syntax/parser/parser_def.hpp"

namespace runir::kr::classifier::parser
{

BOOST_SPIRIT_INSTANTIATE(boolean_feature_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(positive_literal_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(negative_literal_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(literal_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(conjunction_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(disjunction_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(classifier_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)
BOOST_SPIRIT_INSTANTIATE(classifier_root_type, ygg::diagnostics::StringIterator, ygg::diagnostics::StringParserContext)

classifier_root_type const& classifier_root_parser() { return classifier_root; }

}  // namespace runir::kr::classifier::parser
