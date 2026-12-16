// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_XCONDITION_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_XCONDITION_BUILDER_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/indexicals/syntax/register_data.hpp"
#include "runir/kr/policy/syntax/xcondition_data.hpp"
#include "runir/kr/policy/syntax/xcondition_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of XCondition: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::XCondition, C>
{
    urd::key<runir::kr::policy::XCondition> index;
    runir::kr::policy::ConditionOperation operation {};
    std::variant<runir::kr::policy::ArgumentPosition, urd::child<runir::kr::indexicals::Register<runir::kr::description_logic::ConceptTag>, C>>
        object;
    urd::child<runir::kr::features::Feature<runir::kr::features::RelationTag>, C> feature;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operation", &builder::operation>, urd::field<"object", &builder::object>, urd::field<"feature", &builder::feature>> {}; }
};

}  // namespace urd

#endif
