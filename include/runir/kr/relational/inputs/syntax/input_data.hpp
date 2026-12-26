// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_INPUTS_SYNTAX_INPUT_DATA_HPP_
#define RUNIR_KR_RELATIONAL_INPUTS_SYNTAX_INPUT_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <urd/elements/data.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<runir::kr::features::FeatureTag Category>
struct data<runir::kr::relational::inputs::Input<Category>> : urd::move_only
{
    urd::key<runir::kr::relational::inputs::Input<Category>> index;
    runir::kr::features::InputIdentifier<Category> feature;

    data() = default;

    explicit data(runir::kr::features::InputIdentifier<Category> feature_) : index(), feature(std::move(feature_)) {}

    using fields = urd::Fields<urd::field<"feature", &data::feature>>;

    [[nodiscard]] urd::key<runir::kr::relational::inputs::Input<Category>> key() const noexcept
    { return urd::key<runir::kr::relational::inputs::Input<Category>>(index); }
};

}  // namespace urd

#endif
