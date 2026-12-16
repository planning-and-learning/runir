// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_PARSER_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_PARSER_HPP_

#include "runir/kr/classifier/declarations.hpp"

#include <string>
#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr::classifier
{

ClassifierView parse_classifier(const std::string& description, tyr::formalism::DomainView domain, runir::kr::policy::Repository& repository);

}

#endif
