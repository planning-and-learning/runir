// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_LANGUAGES_SEMANTICS_HPP_
#define RUNIR_KR_FEATURES_LANGUAGES_SEMANTICS_HPP_

/// Every feature language's evaluation (outputs) and input binding (inputs): what the hub evaluates through.
/// A new language adds its headers here and its tag to languages.hpp.

#include "runir/kr/arithmetic/outputs/semantics/evaluation.hpp"
#include "runir/kr/datalog/outputs/semantics/evaluation.hpp"
#include "runir/kr/description_logic/inputs/semantics/bind.hpp"
#include "runir/kr/description_logic/outputs/semantics/evaluation.hpp"
#include "runir/kr/description_logic/outputs/semantics/language_evaluation.hpp"
#include "runir/kr/features/languages_syntax.hpp"
#include "runir/kr/indexicals/outputs/semantics/evaluation.hpp"
#include "runir/kr/measures/outputs/semantics/evaluation.hpp"
#include "runir/kr/propositional/outputs/semantics/evaluation.hpp"
#include "runir/kr/relational/outputs/semantics/evaluation.hpp"

#endif
