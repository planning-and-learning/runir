// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONSTRUCTOR_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONSTRUCTOR_DATA_HPP_

#include "runir/kr/description_logic/syntax/role_data.hpp"

#include <boost/mp11.hpp>
#include <cista/containers/variant.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <variant>

namespace runir::kr::description_logic::detail
{

/// The kinds a semantic constructor of Category is one of: its records.
template<CategoryTag Category>
using ConstructorDataTypes = RecordTypes<SemanticFamily, Category>;

/// A semantic constructor of Category: one of ConstructorDataTypes.
template<CategoryTag Category>
using ConstructorDataVariant = urd::index_variant<ConstructorDataTypes<Category>>;

}  // namespace runir::kr::description_logic::detail

namespace urd
{

template<runir::kr::description_logic::CategoryTag Category>
struct data<runir::kr::description_logic::Constructor<Category>>
{
    urd::key<runir::kr::description_logic::Constructor<Category>> index;
    runir::kr::description_logic::detail::ConstructorDataVariant<Category> variant;
    bool is_static = false;

    data() = default;

    data(runir::kr::description_logic::detail::ConstructorDataVariant<Category> variant_, bool is_static_) :
        index(),
        variant(std::move(variant_)),
        is_static(is_static_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &data::variant>, urd::field<"is_static", &data::is_static>> {}; }

    // is_static is derived from the variant before the record is interned (detail::prepare): stored, not identifying.
    static constexpr auto identifying_members() noexcept { return urd::Members<&data::variant> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Constructor<Category>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Constructor<Category>>(index); }
};

}  // namespace urd

#endif
