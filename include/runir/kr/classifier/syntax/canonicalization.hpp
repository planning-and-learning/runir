// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_CANONICALIZATION_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_CANONICALIZATION_HPP_

#include "runir/kr/classifier/syntax/classifier_data.hpp"

#include <urd/elements/canonical.hpp>

namespace runir::kr::classifier
{

inline void canonicalize(urd::data<ClassifierClause>& data) { urd::canonicalize(data.literals); }

inline void canonicalize(urd::data<Classifier>& data)
{
    urd::canonicalize(data.features);
    urd::canonicalize(data.clauses);
}

}  // namespace runir::kr::classifier

#endif
