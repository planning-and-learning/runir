// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_PARSER_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_PARSER_HPP_

#include "runir/kr/classifier/declarations.hpp"

#include <string>
#include <yggdrasil/diagnostics/declarations.hpp>
#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr::classifier
{

ClassifierView parse_classifier(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::Repository& repository);

}

namespace runir::kr::classifier::ast
{
struct Classifier;
}  // namespace runir::kr::classifier::ast

/// Parsing into the abstract syntax tree; the functions above resolve it into records.
namespace runir::kr::classifier::parser
{
ast::Classifier parse_classifier_ast(const std::string& description);
}  // namespace runir::kr::classifier::parser

#endif
