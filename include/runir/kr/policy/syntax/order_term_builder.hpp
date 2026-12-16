// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_ORDER_TERM_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_ORDER_TERM_BUILDER_HPP_

#include "runir/kr/policy/syntax/order_term_data.hpp"
#include "runir/kr/policy/syntax/order_term_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of OrderTerm: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::OrderTerm, C>
{
    urd::key<runir::kr::policy::OrderTerm> index;
    runir::kr::policy::OrderDirection direction {};
    urd::child_variant<
        boost::mp11::mp_transform_q<boost::mp11::mp_bind_front<runir::kr::features::Feature>, runir::kr::description_logic::BooleanOrNumericalTags>,
        C>
        feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"direction", &builder::direction>, urd::field<"feature", &builder::feature>> {}; }
};

}  // namespace urd

#endif
