// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_CLASSIFIER_DATA_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_CLASSIFIER_DATA_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/classifier/declarations.hpp"

#include <cista/containers/string.h>
#include <cista/containers/variant.h>
#include <string>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::kr::classifier
{

/// The boolean feature of a classifier literal (one alternative, mirroring the policy's condition layering).
using ClassifierLiteralVariant = urd::flat_variant<urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>>;

}  // namespace runir::kr::classifier

namespace urd
{

// A literal: a boolean feature together with a polarity (true = the feature must hold, false = negated).
template<>
struct data<runir::kr::classifier::ClassifierLiteral>
{
    urd::key<runir::kr::classifier::ClassifierLiteral> index;
    runir::kr::classifier::ClassifierLiteralVariant feature;
    bool polarity = true;

    data() = default;

    data(runir::kr::classifier::ClassifierLiteralVariant feature_, bool polarity_) : index(), feature(std::move(feature_)), polarity(polarity_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &data::feature>, urd::field<"polarity", &data::polarity>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::classifier::ClassifierLiteral> key() const noexcept { return urd::key<runir::kr::classifier::ClassifierLiteral>(index); }
};

// A clause: a conjunction of literals.
template<>
struct data<runir::kr::classifier::ClassifierClause>
{
    urd::key<runir::kr::classifier::ClassifierClause> index;
    urd::Store<urd::sequence<urd::index<runir::kr::classifier::ClassifierLiteral>>, urd::flat> literals;

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::classifier::ClassifierLiteral>>, urd::flat> literals_) : index(), literals(std::move(literals_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"literals", &data::literals>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::classifier::ClassifierClause> key() const noexcept { return urd::key<runir::kr::classifier::ClassifierClause>(index); }
};

// A classifier: named boolean features + a DNF (disjunction of clauses).
template<>
struct data<runir::kr::classifier::Classifier>
{
    urd::key<runir::kr::classifier::Classifier> index;
    urd::flat_string symbol;
    urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>>, urd::flat> features;
    urd::Store<urd::sequence<urd::index<runir::kr::classifier::ClassifierClause>>, urd::flat> clauses;

    data() = default;

    data(urd::flat_string symbol_,
         urd::Store<urd::sequence<urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>>, urd::flat> features_,
         urd::Store<urd::sequence<urd::index<runir::kr::classifier::ClassifierClause>>, urd::flat> clauses_) :
        index(),
        symbol(std::move(symbol_)),
        features(std::move(features_)),
        clauses(std::move(clauses_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"symbol", &data::symbol>, urd::field<"features", &data::features>, urd::field<"clauses", &data::clauses>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::classifier::Classifier> key() const noexcept { return urd::key<runir::kr::classifier::Classifier>(index); }
};

}  // namespace urd

#endif
