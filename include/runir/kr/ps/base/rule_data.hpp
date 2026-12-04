// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_RULE_DATA_HPP_
#define RUNIR_KR_PS_BASE_RULE_DATA_HPP_

#include "runir/kr/ps/base/declarations.hpp"
#include "runir/kr/ps/declarations.hpp"

#include <cista/containers/string.h>
#include <string>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

template<>
struct data<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>>
{
    urd::key<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>> index;
    urd::flat_string symbol;
    runir::kr::ps::ConditionList<runir::kr::BaseFamilyTag> conditions;
    runir::kr::ps::EffectList<runir::kr::BaseFamilyTag> effects;

    data() = default;

    data(urd::flat_string symbol_,
         runir::kr::ps::ConditionList<runir::kr::BaseFamilyTag> conditions_,
         runir::kr::ps::EffectList<runir::kr::BaseFamilyTag> effects_) :
        index(),
        symbol(std::move(symbol_)),
        conditions(std::move(conditions_)),
        effects(std::move(effects_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"symbol", &data::symbol>, urd::field<"conditions", &data::conditions>, urd::field<"effects", &data::effects>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::symbol, &data::conditions, &data::effects> {}; }

    static constexpr auto cista_members() noexcept { return urd::Members<&data::index, &data::symbol, &data::conditions, &data::effects> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>> key() const noexcept
    { return urd::key<runir::kr::ps::Rule<runir::kr::BaseFamilyTag>>(index); }
};

}  // namespace urd

#endif
