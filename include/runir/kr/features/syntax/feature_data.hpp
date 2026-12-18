// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_FEATURE_DATA_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_FEATURE_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"

#include <boost/mp11.hpp>
#include <cista/containers/variant.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <variant>

namespace runir::kr::features
{

/// The concrete feature a feature of FeatureTag holds: one alternative per feature language.
template<runir::kr::features::FeatureTag FeatureTag>
using FeatureVariant = boost::mp11::mp_apply<urd::flat_variant, boost::mp11::mp_transform<urd::index, ConcreteFeatureTypes<FeatureTag>>>;

}  // namespace runir::kr::features

namespace urd
{

template<runir::kr::features::FeatureTag FeatureTag>
struct data<runir::kr::features::Feature<FeatureTag>>
{
    urd::key<runir::kr::features::Feature<FeatureTag>> index;
    runir::kr::features::FeatureVariant<FeatureTag> variant;
    /// The name a policy refers to it by; empty for an anonymous feature (one an expression binds to an input).
    urd::flat_string symbol;
    /// Whether its value is the same in every state of a task: its language's expression is, its inputs as their bound
    /// features (docs/evaluation/full-and-delta.rst).
    bool is_static = false;

    data() = default;

    data(runir::kr::features::FeatureVariant<FeatureTag> variant_, urd::flat_string symbol_, bool is_static_) :
        index(),
        variant(std::move(variant_)),
        symbol(std::move(symbol_)),
        is_static(is_static_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"variant", &data::variant>, urd::field<"symbol", &data::symbol>, urd::field<"is_static", &data::is_static>> {}; }

    // is_static is derived from the variant before the record is interned (prepare_for_insert): stored, not identifying.
    static constexpr auto identifying_members() noexcept { return urd::Members<&data::variant, &data::symbol> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::features::Feature<FeatureTag>> key() const noexcept
    { return urd::key<runir::kr::features::Feature<FeatureTag>>(index); }
};

}  // namespace urd

#endif
