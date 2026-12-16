// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SEMANTICS_DENOTATION_DATA_HPP_
#define RUNIR_SEMANTICS_DENOTATION_DATA_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_storage.hpp"

#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace urd
{

template<>
struct data<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::BooleanTag>>
{
    urd::key<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::BooleanTag>> index;
    bool value = false;

    data() = default;

    explicit data(bool value_) noexcept : value(value_) {}

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"value", &data::value>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::BooleanTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::BooleanTag>>(index); }
};

template<>
struct data<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::NumericalTag>>
{
    urd::key<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::NumericalTag>> index;
    ygg::uint_t value = 0;

    data() = default;

    explicit data(ygg::uint_t value_) noexcept : value(value_) {}

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"value", &data::value>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::NumericalTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::NumericalTag>>(index); }
};

/// A concept's or role's denotation: what it denotes over num_objects objects (values: a concept's objects, a role's
/// pairs of them), as the words of its bits. Its repository packs it into a pool of its own (DenotationPool), its
/// builder holds its bits (DenotationBitset), and a view reads them in place (DenotationBits).
template<runir::kr::description_logic::ConceptOrRoleTag Category>
struct data<runir::kr::description_logic::semantics::Denotation<Category>>
{
    urd::key<runir::kr::description_logic::semantics::Denotation<Category>> index;
    ygg::uint_t num_objects = 0;
    runir::kr::description_logic::semantics::DenotationWords<Category> values;

    data() = default;

    data(ygg::uint_t num_objects_, runir::kr::description_logic::semantics::DenotationWords<Category> values_) : index(), num_objects(num_objects_), values(std::move(values_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"num_objects", &data::num_objects>, urd::field<"values", &data::values>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::semantics::Denotation<Category>> key() const noexcept
    { return urd::key<runir::kr::description_logic::semantics::Denotation<Category>>(index); }
};

}

#endif
