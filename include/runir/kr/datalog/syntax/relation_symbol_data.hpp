// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_RELATION_SYMBOL_DATA_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_RELATION_SYMBOL_DATA_HPP_

#include "runir/kr/datalog/declarations.hpp"

#include <cstddef>
#include <span>
#include <string_view>
#include <urd/elements/flat_containers.hpp>
#include <urd/elements/index.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace urd
{

template<>
struct data<runir::kr::datalog::RelationSymbol>
{
    urd::key<runir::kr::datalog::RelationSymbol> index;
    /// A derived relation's id is its relation in the compiled program.
    size_t id = 0;
    size_t arity = 0;
    /// Whether it is an input relation, read from input slot `input_slot`; a cleared record is derived.
    bool input = false;
    size_t input_slot = 0;
    urd::flat_string name;
    /// A derived relation whose last column is a weight: per row of the other columns, the least derivable weight.
    bool weighted = false;

    data() = default;

    data(size_t id_, size_t arity_, bool input_, size_t input_slot_, urd::flat_string name_, bool weighted_) :
        id(id_),
        arity(arity_),
        input(input_),
        input_slot(input_slot_),
        name(std::move(name_)),
        weighted(weighted_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"id", &data::id>,
                           urd::field<"arity", &data::arity>,
                           urd::field<"input", &data::input>,
                           urd::field<"input_slot", &data::input_slot>,
                           urd::field<"name", &data::name>,
                           urd::field<"weighted", &data::weighted>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::datalog::RelationSymbol> key() const noexcept { return urd::key<runir::kr::datalog::RelationSymbol>(index); }
};

}  // namespace urd

#endif
