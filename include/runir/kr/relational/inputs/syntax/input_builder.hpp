// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_INPUTS_SYNTAX_INPUT_BUILDER_HPP_
#define RUNIR_KR_RELATIONAL_INPUTS_SYNTAX_INPUT_BUILDER_HPP_

#include "runir/kr/relational/inputs/syntax/input_data.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

template<runir::kr::features::FeatureTag Category, typename C>
struct builder<runir::kr::relational::inputs::Input<Category>, C>
{
    urd::key<runir::kr::relational::inputs::Input<Category>> index;
    runir::kr::features::InputIdentifier<Category> feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>> {}; }
};

}  // namespace urd

#endif
