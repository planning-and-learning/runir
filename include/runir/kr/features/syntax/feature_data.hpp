// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_FEATURE_DATA_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_FEATURE_DATA_HPP_

#include "runir/kr/features/declarations.hpp"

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

    data() = default;

    explicit data(runir::kr::features::FeatureVariant<FeatureTag> variant_) : index(), variant(std::move(variant_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &data::variant>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::features::Feature<FeatureTag>> key() const noexcept
    { return urd::key<runir::kr::features::Feature<FeatureTag>>(index); }
};

}  // namespace urd

#endif
