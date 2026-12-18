// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_INPUTS_SYNTAX_INPUT_BUILDER_HPP_
#define RUNIR_KR_PROPOSITIONAL_INPUTS_SYNTAX_INPUT_BUILDER_HPP_

#include "runir/kr/propositional/inputs/syntax/input_data.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

template<typename C>
struct builder<runir::kr::propositional::inputs::Input, C>
{
    urd::key<runir::kr::propositional::inputs::Input> index;
    runir::kr::features::InputIdentifier<runir::kr::features::BooleanTag> feature;
    bool is_static {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>, urd::field<"is_static", &builder::is_static>> {}; }
};

}  // namespace urd

#endif
