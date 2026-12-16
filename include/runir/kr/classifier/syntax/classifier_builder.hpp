// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_CLASSIFIER_BUILDER_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_CLASSIFIER_BUILDER_HPP_

#include "runir/kr/classifier/syntax/classifier_data.hpp"
#include "runir/kr/classifier/syntax/classifier_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of ClassifierLiteral: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::classifier::ClassifierLiteral, C>
{
    urd::key<runir::kr::classifier::ClassifierLiteral> index;
    std::variant<urd::child<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>, C>> feature;
    bool polarity {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>, urd::field<"polarity", &builder::polarity>> {}; }
};

/// The builder of ClassifierClause: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::classifier::ClassifierClause, C>
{
    urd::key<runir::kr::classifier::ClassifierClause> index;
    urd::Store<urd::sequence<urd::child<runir::kr::classifier::ClassifierLiteral, C>>> literals;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"literals", &builder::literals>> {}; }
};

/// The builder of Classifier: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::classifier::Classifier, C>
{
    urd::key<runir::kr::classifier::Classifier> index;
    urd::flat_string symbol;
    urd::Store<urd::sequence<urd::child<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>, C>>> features;
    urd::Store<urd::sequence<urd::child<runir::kr::classifier::ClassifierClause, C>>> clauses;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"symbol", &builder::symbol>, urd::field<"features", &builder::features>, urd::field<"clauses", &builder::clauses>> {}; }
};

}  // namespace urd

#endif
