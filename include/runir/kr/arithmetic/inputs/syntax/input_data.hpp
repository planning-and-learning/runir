// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_INPUTS_SYNTAX_INPUT_DATA_HPP_
#define RUNIR_KR_ARITHMETIC_INPUTS_SYNTAX_INPUT_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/arithmetic/declarations.hpp"

#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<>
struct data<runir::kr::arithmetic::inputs::Input>
{
    urd::key<runir::kr::arithmetic::inputs::Input> index;
    runir::kr::features::InputIdentifier<runir::kr::features::NumericalTag> feature;

    data() = default;

    explicit data(runir::kr::features::InputIdentifier<runir::kr::features::NumericalTag> feature_) : index(), feature(std::move(feature_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &data::feature>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::arithmetic::inputs::Input> key() const noexcept { return urd::key<runir::kr::arithmetic::inputs::Input>(index); }
};

}  // namespace urd

#endif
