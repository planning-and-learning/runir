// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DL_FEATURE_DATA_HPP_
#define RUNIR_KR_POLICY_DL_FEATURE_DATA_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/policy/dl/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/feature_data.hpp"

#include <cista/containers/string.h>
#include <concepts>
#include <string>
#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace runir::kr::policy::dl
{

template<runir::kr::policy::dl::FeatureTag FeatureTag>
struct FeatureExpression
{
    using Type = runir::kr::dl::Constructor<FeatureTag>;
};

template<>
struct FeatureExpression<QueryFeature>
{
    using Type = runir::kr::dl::Query<>;
};

}  // namespace runir::kr::policy::dl

namespace urd
{

template<runir::kr::policy::dl::FeatureTag FeatureTag>
struct data<runir::kr::policy::ConcreteFeature<FeatureTag>>
{
    urd::key<runir::kr::policy::ConcreteFeature<FeatureTag>> index;
    urd::index<typename runir::kr::policy::dl::FeatureExpression<FeatureTag>::Type> feature;
    urd::flat_string symbol;

    data() = default;

    data(urd::index<typename runir::kr::policy::dl::FeatureExpression<FeatureTag>::Type> feature_, urd::flat_string symbol_) :
        index(),
        feature(std::move(feature_)),
        symbol(std::move(symbol_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &data::feature>, urd::field<"symbol", &data::symbol>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::ConcreteFeature<FeatureTag>> key() const noexcept
    { return urd::key<runir::kr::policy::ConcreteFeature<FeatureTag>>(index); }
};

}  // namespace urd

#endif
