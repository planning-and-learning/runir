// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SYNTAX_INPUT_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SYNTAX_INPUT_BUILDER_HPP_

#include "runir/kr/description_logic/inputs/syntax/input_data.hpp"
#include "runir/kr/description_logic/inputs/syntax/input_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Input: its record's members, each the counterpart of its record's.
template<runir::kr::description_logic::CategoryTag Category, typename C>
struct builder<runir::kr::description_logic::inputs::Input<Category>, C>
{
    urd::key<runir::kr::description_logic::inputs::Input<Category>> index;
    runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>> {}; }
};

}  // namespace urd

#endif
