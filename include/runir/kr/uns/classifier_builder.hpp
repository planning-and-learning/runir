// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_UNS_CLASSIFIER_BUILDER_HPP_
#define RUNIR_KR_UNS_CLASSIFIER_BUILDER_HPP_

#include "runir/kr/uns/classifier_data.hpp"
#include "runir/kr/uns/classifier_view.hpp"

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
struct builder<runir::kr::uns::ClassifierLiteral, C>
{
    urd::key<runir::kr::uns::ClassifierLiteral> index;
    std::variant<urd::child<runir::kr::ps::Feature<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>, C>> feature;
    bool polarity {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>, urd::field<"polarity", &builder::polarity>> {}; }
};

/// The builder of ClassifierClause: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::uns::ClassifierClause, C>
{
    urd::key<runir::kr::uns::ClassifierClause> index;
    urd::Store<urd::sequence<urd::child<runir::kr::uns::ClassifierLiteral, C>>> literals;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"literals", &builder::literals>> {}; }
};

/// The builder of Classifier: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::uns::Classifier, C>
{
    urd::key<runir::kr::uns::Classifier> index;
    urd::flat_string symbol;
    urd::Store<urd::sequence<urd::child<runir::kr::ps::Feature<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>, C>>> features;
    urd::Store<urd::sequence<urd::child<runir::kr::uns::ClassifierClause, C>>> clauses;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"symbol", &builder::symbol>, urd::field<"features", &builder::features>, urd::field<"clauses", &builder::clauses>> {}; }
};

}  // namespace urd

#endif
