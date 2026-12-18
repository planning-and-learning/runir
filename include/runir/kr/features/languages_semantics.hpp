// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_LANGUAGES_SEMANTICS_HPP_
#define RUNIR_KR_FEATURES_LANGUAGES_SEMANTICS_HPP_

/// Every feature language's evaluation (outputs) and input binding (inputs): what the hub evaluates through.
/// A new language adds its headers here and its tag to languages.hpp.

#include "runir/kr/arithmetic/outputs/semantics/evaluation.hpp"
#include "runir/kr/atoms/outputs/semantics/evaluation.hpp"
#include "runir/kr/datalog/outputs/semantics/evaluation.hpp"
#include "runir/kr/description_logic/outputs/semantics/evaluation.hpp"
#include "runir/kr/features/languages_syntax.hpp"
#include "runir/kr/indexicals/outputs/semantics/evaluation.hpp"
#include "runir/kr/measures/outputs/semantics/evaluation.hpp"
#include "runir/kr/propositional/outputs/semantics/evaluation.hpp"
#include "runir/kr/relational/outputs/semantics/evaluation.hpp"

#include <boost/mp11.hpp>

namespace runir::kr::features
{

/// The units of each language of FeatureLanguages, in its order.
using LanguageUnits = boost::mp11::mp_list<runir::kr::atoms::outputs::Units,
                                           runir::kr::indexicals::outputs::Units,
                                           runir::kr::description_logic::outputs::Units,
                                           runir::kr::relational::outputs::Units,
                                           runir::kr::datalog::outputs::Units,
                                           runir::kr::measures::outputs::Units,
                                           runir::kr::arithmetic::outputs::Units,
                                           runir::kr::propositional::outputs::Units>;

// NOLINTNEXTLINE(misc-redundant-expression): two lists' sizes, equal as the assertion demands.
static_assert(boost::mp11::mp_size<LanguageUnits>::value == boost::mp11::mp_size<FeatureLanguages>::value);

}  // namespace runir::kr::features

#endif
