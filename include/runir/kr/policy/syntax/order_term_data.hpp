// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_ORDER_TERM_DATA_HPP_
#define RUNIR_KR_POLICY_SYNTAX_ORDER_TERM_DATA_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <cista/containers/variant.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <variant>

namespace runir::kr::policy
{

/// The feature an order term orders by: a boolean or numerical feature.
using OrderTermFeature = urd::index_variant<
    boost::mp11::mp_transform_q<boost::mp11::mp_bind_front<runir::kr::features::Feature>, runir::kr::description_logic::BooleanOrNumericalTags>>;

}  // namespace runir::kr::policy

namespace urd
{

template<>
struct data<runir::kr::policy::OrderTerm>
{
    urd::key<runir::kr::policy::OrderTerm> index;
    runir::kr::policy::OrderDirection direction = runir::kr::policy::OrderDirection::MIN;
    runir::kr::policy::OrderTermFeature feature;

    data() = default;

    data(runir::kr::policy::OrderDirection direction_, runir::kr::policy::OrderTermFeature feature_) :
        index(),
        direction(direction_),
        feature(std::move(feature_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"direction", &data::direction>, urd::field<"feature", &data::feature>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::OrderTerm> key() const noexcept { return urd::key<runir::kr::policy::OrderTerm>(index); }
};

}  // namespace urd

#endif
