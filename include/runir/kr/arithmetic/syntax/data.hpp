// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_SYNTAX_DATA_HPP_
#define RUNIR_KR_ARITHMETIC_SYNTAX_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/arithmetic/declarations.hpp"

#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

#include <utility>

namespace urd
{

template<>
struct data<runir::kr::arithmetic::Constant>
{
    urd::key<runir::kr::arithmetic::Constant> index;
    ygg::uint_t value = 0;

    data() = default;

    explicit data(ygg::uint_t value_) : index(), value(std::move(value_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"value", &data::value>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::arithmetic::Constant> key() const noexcept { return urd::key<runir::kr::arithmetic::Constant>(index); }
};

template<>
struct data<runir::kr::arithmetic::Input>
{
    urd::key<runir::kr::arithmetic::Input> index;
    runir::kr::features::InputIdentifier<runir::kr::features::NumericalTag> feature;

    data() = default;

    explicit data(runir::kr::features::InputIdentifier<runir::kr::features::NumericalTag> feature_) : index(), feature(std::move(feature_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &data::feature>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::arithmetic::Input> key() const noexcept { return urd::key<runir::kr::arithmetic::Input>(index); }
};

template<runir::kr::arithmetic::OperatorKind O>
struct data<runir::kr::arithmetic::BinaryOperator<O>>
{
    urd::key<runir::kr::arithmetic::BinaryOperator<O>> index;
    O operation {};
    runir::kr::arithmetic::Term left_operand {};
    runir::kr::arithmetic::Term right_operand {};

    data() = default;

    data(O operation_, runir::kr::arithmetic::Term left_operand_, runir::kr::arithmetic::Term right_operand_) : index(), operation(std::move(operation_)), left_operand(std::move(left_operand_)), right_operand(std::move(right_operand_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operation", &data::operation>,
                           urd::field<"left_operand", &data::left_operand>,
                           urd::field<"right_operand", &data::right_operand>> {};
    }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::arithmetic::BinaryOperator<O>> key() const noexcept { return urd::key<runir::kr::arithmetic::BinaryOperator<O>>(index); }
};

}  // namespace urd

#endif
