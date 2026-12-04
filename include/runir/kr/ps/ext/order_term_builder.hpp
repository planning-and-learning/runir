// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_ORDER_TERM_BUILDER_HPP_
#define RUNIR_KR_PS_EXT_ORDER_TERM_BUILDER_HPP_

#include "runir/kr/ps/ext/order_term_data.hpp"
#include "runir/kr/ps/ext/order_term_view.hpp"

#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of OrderTerm: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::ps::ext::OrderTerm, C>
{
    urd::key<runir::kr::ps::ext::OrderTerm> index;
    runir::kr::ps::ext::OrderDirection direction = runir::kr::ps::ext::OrderDirection::MIN;
    urd::child_variant<boost::mp11::mp_transform_q<boost::mp11::mp_bind_front<runir::kr::ps::Feature, runir::kr::ExtFamilyTag>, runir::kr::dl::BooleanOrNumericalTags>, C> feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"direction", &builder::direction>, urd::field<"feature", &builder::feature>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::direction, &builder::feature> {}; }
};

}  // namespace urd

#endif
