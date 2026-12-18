// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_NOT_DATA_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_NOT_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/propositional/declarations.hpp"
#include "runir/kr/propositional/inputs/syntax/input_data.hpp"

#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<>
struct data<runir::kr::propositional::Not>
{
    urd::key<runir::kr::propositional::Not> index;
    runir::kr::propositional::Expression operand {};
    bool is_static = false;  ///< Derived before insertion (prepare_for_insert): stored, not identifying.

    data() = default;

    data(runir::kr::propositional::Expression operand_, bool is_static_) : index(), operand(std::move(operand_)), is_static(is_static_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"is_static", &data::is_static>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::propositional::Not> key() const noexcept { return urd::key<runir::kr::propositional::Not>(index); }
};

}  // namespace urd

#endif
