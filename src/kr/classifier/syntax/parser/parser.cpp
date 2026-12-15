// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/classifier/syntax/parser.hpp"

#include <yggdrasil/diagnostics/x3.hpp>
#include "kr/classifier/syntax/parser/parsers.hpp"

#include <sstream>

namespace runir::kr::classifier::parser
{

ast::Classifier parse_classifier_ast(const std::string& description)
{
    auto first = description.cbegin();
    const auto last = description.cend();
    auto result = ast::Classifier {};
    auto errors = std::ostringstream {};
    auto error_handler = ygg::diagnostics::StringErrorHandler(first, last, errors);

    if (!ygg::diagnostics::parse_full(first, last, classifier_root_parser(), result, error_handler))
        throw ygg::diagnostics::DiagnosticContext::parse_error(error_handler, "Failed to parse DL classifier description.", first);

    return result;
}

}  // namespace runir::kr::classifier::parser
