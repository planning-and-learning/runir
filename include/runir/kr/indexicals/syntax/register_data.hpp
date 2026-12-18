// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_REGISTER_DATA_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_REGISTER_DATA_HPP_

#include "runir/kr/indexicals/outputs/declarations.hpp"

#include <cista/containers/string.h>
#include <string>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace urd
{

template<>
struct data<runir::kr::indexicals::Register>
{
    urd::key<runir::kr::indexicals::Register> index;
    urd::flat_string name;
    ygg::uint_t arity {};
    runir::kr::features::RegisterIdentifier identifier;

    data() = default;

    data(urd::flat_string name_, ygg::uint_t arity_, runir::kr::features::RegisterIdentifier identifier_) :
        index(),
        name(std::move(name_)),
        arity(arity_),
        identifier(identifier_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"name", &data::name>, urd::field<"arity", &data::arity>, urd::field<"identifier", &data::identifier>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::indexicals::Register> key() const noexcept { return urd::key<runir::kr::indexicals::Register>(index); }
};

}  // namespace urd

#endif
