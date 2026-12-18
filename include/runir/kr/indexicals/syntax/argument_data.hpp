// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_ARGUMENT_DATA_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_ARGUMENT_DATA_HPP_

#include "runir/kr/indexicals/outputs/declarations.hpp"

#include <cista/containers/string.h>
#include <string>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace urd
{

template<runir::kr::features::BooleanOrNumericalTag Category>
struct data<runir::kr::indexicals::Argument<Category>>
{
    urd::key<runir::kr::indexicals::Argument<Category>> index;
    urd::flat_string name;
    runir::kr::features::ArgumentIdentifier<Category> identifier;

    data() = default;

    data(urd::flat_string name_, runir::kr::features::ArgumentIdentifier<Category> identifier_) : index(), name(std::move(name_)), identifier(identifier_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &data::name>, urd::field<"identifier", &data::identifier>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::indexicals::Argument<Category>> key() const noexcept
    { return urd::key<runir::kr::indexicals::Argument<Category>>(index); }
};

/// A relation argument also has its arity.
template<>
struct data<runir::kr::indexicals::Argument<runir::kr::features::RelationTag>>
{
    urd::key<runir::kr::indexicals::Argument<runir::kr::features::RelationTag>> index;
    urd::flat_string name;
    ygg::uint_t arity {};
    runir::kr::features::ArgumentIdentifier<runir::kr::features::RelationTag> identifier;

    data() = default;

    data(urd::flat_string name_, ygg::uint_t arity_, runir::kr::features::ArgumentIdentifier<runir::kr::features::RelationTag> identifier_) :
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

    [[nodiscard]] urd::key<runir::kr::indexicals::Argument<runir::kr::features::RelationTag>> key() const noexcept
    { return urd::key<runir::kr::indexicals::Argument<runir::kr::features::RelationTag>>(index); }
};

}  // namespace urd

#endif
