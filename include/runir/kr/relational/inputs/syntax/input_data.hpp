// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_INPUTS_SYNTAX_INPUT_DATA_HPP_
#define RUNIR_KR_RELATIONAL_INPUTS_SYNTAX_INPUT_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<runir::kr::features::FeatureTag Category>
struct data<runir::kr::relational::inputs::Input<Category>>
{
    urd::key<runir::kr::relational::inputs::Input<Category>> index;
    runir::kr::features::InputIdentifier<Category> feature;

    data() = default;

    explicit data(runir::kr::features::InputIdentifier<Category> feature_) : index(), feature(std::move(feature_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &data::feature>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::inputs::Input<Category>> key() const noexcept
    { return urd::key<runir::kr::relational::inputs::Input<Category>>(index); }
};

}  // namespace urd

#endif
