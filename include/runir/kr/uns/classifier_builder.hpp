// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_UNS_CLASSIFIER_BUILDER_HPP_
#define RUNIR_KR_UNS_CLASSIFIER_BUILDER_HPP_

#include "runir/kr/uns/classifier_data.hpp"
#include "runir/kr/uns/classifier_view.hpp"

#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of ClassifierLiteral: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::uns::ClassifierLiteral, C>
{
    urd::key<runir::kr::uns::ClassifierLiteral> index;
    std::variant<urd::child<runir::kr::ps::Feature<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>, C>> feature;
    bool polarity = true;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>, urd::field<"polarity", &builder::polarity>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::feature, &builder::polarity> {}; }
};

/// The builder of ClassifierClause: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::uns::ClassifierClause, C>
{
    urd::key<runir::kr::uns::ClassifierClause> index;
    std::vector<urd::child<runir::kr::uns::ClassifierLiteral, C>> literals;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"literals", &builder::literals>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::literals> {}; }
};

/// The builder of Classifier: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::uns::Classifier, C>
{
    urd::key<runir::kr::uns::Classifier> index;
    urd::flat_string symbol;
    std::vector<urd::child<runir::kr::ps::Feature<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>, C>> features;
    std::vector<urd::child<runir::kr::uns::ClassifierClause, C>> clauses;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"symbol", &builder::symbol>, urd::field<"features", &builder::features>, urd::field<"clauses", &builder::clauses>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::symbol, &builder::features, &builder::clauses> {}; }
};

}  // namespace urd

#endif
