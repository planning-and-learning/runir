// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_FEATURE_DATA_HPP_
#define RUNIR_KR_POLICY_FEATURE_DATA_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/dl/declarations.hpp"

#include <cista/containers/variant.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <variant>

namespace runir::kr::policy
{

/// The concrete feature a feature of FeatureTag holds (one alternative: a DL feature).
template<runir::kr::policy::dl::FeatureTag FeatureTag>
using FeatureVariant = urd::flat_variant<urd::index<runir::kr::policy::ConcreteFeature<FeatureTag>>>;

}  // namespace runir::kr::policy

namespace urd
{

template<runir::kr::policy::dl::FeatureTag FeatureTag>
struct data<runir::kr::policy::Feature<FeatureTag>>
{
    urd::key<runir::kr::policy::Feature<FeatureTag>> index;
    runir::kr::policy::FeatureVariant<FeatureTag> variant;

    data() = default;

    explicit data(runir::kr::policy::FeatureVariant<FeatureTag> variant_) : index(), variant(std::move(variant_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &data::variant>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::Feature<FeatureTag>> key() const noexcept
    { return urd::key<runir::kr::policy::Feature<FeatureTag>>(index); }
};

}  // namespace urd

#endif
