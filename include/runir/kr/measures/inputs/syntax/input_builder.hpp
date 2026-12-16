// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_INPUTS_SYNTAX_INPUT_BUILDER_HPP_
#define RUNIR_KR_MEASURES_INPUTS_SYNTAX_INPUT_BUILDER_HPP_

#include "runir/kr/measures/inputs/syntax/input_data.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

template<typename C>
struct builder<runir::kr::measures::inputs::Input, C>
{
    urd::key<runir::kr::measures::inputs::Input> index;
    runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>> {}; }
};

}  // namespace urd

#endif
