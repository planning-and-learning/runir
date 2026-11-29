// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_UNS_DL_PARSER_PARSER_HPP_
#define RUNIR_KR_UNS_DL_PARSER_PARSER_HPP_

#include "runir/kr/uns/dl/ast/ast.hpp"

#include <string>

namespace runir::kr::uns::dl::parser
{

ast::Classifier parse_classifier_ast(const std::string& description);

}

#endif
