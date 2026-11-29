// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_DL_PARSER_PARSER_HPP_
#define RUNIR_KR_PS_BASE_DL_PARSER_PARSER_HPP_

#include "runir/kr/ps/base/dl/ast/ast.hpp"

#include <string>

namespace runir::kr::ps::base::dl::parser
{

ast::Sketch<runir::kr::BaseFamilyTag> parse_sketch_ast(const std::string& description);

}

#endif
