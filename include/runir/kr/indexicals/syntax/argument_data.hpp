// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_ARGUMENT_DATA_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_ARGUMENT_DATA_HPP_

#include "runir/kr/indexicals/adaptors/declarations.hpp"

#include <cista/containers/string.h>
#include <string>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<runir::kr::description_logic::ValueCategoryTag Category>
struct data<runir::kr::indexicals::Argument<Category>>
{
    urd::key<runir::kr::indexicals::Argument<Category>> index;
    urd::flat_string name;
    runir::kr::description_logic::ArgumentIdentifier<Category> identifier;

    data() = default;

    data(urd::flat_string name_, runir::kr::description_logic::ArgumentIdentifier<Category> identifier_) : index(), name(std::move(name_)), identifier(identifier_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &data::name>, urd::field<"identifier", &data::identifier>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::indexicals::Argument<Category>> key() const noexcept { return urd::key<runir::kr::indexicals::Argument<Category>>(index); }
};

}  // namespace urd

#endif
