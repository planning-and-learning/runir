// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_BINARY_OPERATOR_DATA_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_BINARY_OPERATOR_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/propositional/declarations.hpp"
#include "runir/kr/propositional/inputs/syntax/input_data.hpp"

#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<runir::kr::propositional::OperatorKind O>
struct data<runir::kr::propositional::BinaryOperator<O>>
{
    urd::key<runir::kr::propositional::BinaryOperator<O>> index;
    O operation {};
    runir::kr::propositional::Expression left_operand {};
    runir::kr::propositional::Expression right_operand {};
    bool is_static = false;  ///< Derived before insertion (prepare_for_insert): stored, not identifying.

    data() = default;

    data(O operation_, runir::kr::propositional::Expression left_operand_, runir::kr::propositional::Expression right_operand_, bool is_static_) :
        index(),
        operation(std::move(operation_)),
        left_operand(std::move(left_operand_)),
        right_operand(std::move(right_operand_)),
        is_static(is_static_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operation", &data::operation>,
                           urd::field<"left_operand", &data::left_operand>,
                           urd::field<"right_operand", &data::right_operand>,
                           urd::field<"is_static", &data::is_static>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::propositional::BinaryOperator<O>> key() const noexcept
    { return urd::key<runir::kr::propositional::BinaryOperator<O>>(index); }
};

}  // namespace urd

#endif
