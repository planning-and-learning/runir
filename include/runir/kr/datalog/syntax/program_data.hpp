// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_PROGRAM_DATA_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_PROGRAM_DATA_HPP_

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
struct data<runir::kr::datalog::Program>
{
    urd::key<runir::kr::datalog::Program> index;
    urd::Store<urd::sequence<urd::index<runir::kr::datalog::Rule>>, urd::flat> rules;

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::datalog::Rule>>, urd::flat> rules_) : rules(std::move(rules_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"rules", &data::rules>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::datalog::Program> key() const noexcept { return urd::key<runir::kr::datalog::Program>(index); }
};

}  // namespace urd

#endif
