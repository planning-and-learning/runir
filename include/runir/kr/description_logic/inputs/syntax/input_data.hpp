// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SYNTAX_INPUT_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SYNTAX_INPUT_DATA_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"

#include <cista/containers/string.h>
#include <string>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<runir::kr::description_logic::CategoryTag Category>
struct data<runir::kr::description_logic::inputs::Input<Category>>
{
    urd::key<runir::kr::description_logic::inputs::Input<Category>> index;
    runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> feature;

    data() = default;

    explicit data(runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> feature_) : index(), feature(feature_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &data::feature>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::inputs::Input<Category>> key() const noexcept
    { return urd::key<runir::kr::description_logic::inputs::Input<Category>>(index); }
};

}  // namespace urd

#endif
