// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_DL_FEATURE_DATA_HPP_
#define RUNIR_KR_PS_DL_FEATURE_DATA_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/ps/dl/declarations.hpp"
#include "runir/kr/ps/family_traits.hpp"
#include "runir/kr/ps/feature_data.hpp"

#include <cista/containers/string.h>
#include <concepts>
#include <string>
#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace runir::kr::ps::dl
{

template<runir::kr::FamilyTag Family, runir::kr::ps::dl::FeatureTag FeatureTag>
struct FeatureExpression
{
    using Type = runir::kr::dl::Constructor<FeatureTag>;
};

template<runir::kr::FamilyTag Family>
struct FeatureExpression<Family, QueryFeature>
{
    using Type = runir::kr::dl::Query<>;
};

}  // namespace runir::kr::ps::dl

namespace urd
{

template<runir::kr::FamilyTag Family, runir::kr::ps::dl::FeatureTag FeatureTag>
struct data<runir::kr::ps::ConcreteFeature<Family, FeatureTag>>
{
    urd::key<runir::kr::ps::ConcreteFeature<Family, FeatureTag>> index;
    urd::index<typename runir::kr::ps::dl::FeatureExpression<Family, FeatureTag>::Type> feature;
    urd::flat_string symbol;

    data() = default;

    data(urd::index<typename runir::kr::ps::dl::FeatureExpression<Family, FeatureTag>::Type> feature_, urd::flat_string symbol_) :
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

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::feature, &data::symbol> {}; }

    static constexpr auto cista_members() noexcept { return urd::Members<&data::index, &data::feature, &data::symbol> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::ConcreteFeature<Family, FeatureTag>> key() const noexcept
    { return urd::key<runir::kr::ps::ConcreteFeature<Family, FeatureTag>>(index); }
};

}  // namespace urd

#endif
