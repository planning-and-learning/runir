// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_DATA_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/propositional/declarations.hpp"

#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>

#include <utility>

namespace urd
{

template<typename Tag>
struct data<runir::kr::propositional::Atom<Tag>>
{
    urd::key<runir::kr::propositional::Atom<Tag>> index;
    urd::index<tyr::formalism::Predicate<runir::kr::propositional::TagFactKind<Tag>>> predicate {};
    bool polarity = false;

    data() = default;

    data(urd::index<tyr::formalism::Predicate<runir::kr::propositional::TagFactKind<Tag>>> predicate_, bool polarity_) : index(), predicate(std::move(predicate_)), polarity(std::move(polarity_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &data::predicate>, urd::field<"polarity", &data::polarity>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::propositional::Atom<Tag>> key() const noexcept { return urd::key<runir::kr::propositional::Atom<Tag>>(index); }
};

template<>
struct data<runir::kr::propositional::Constant>
{
    urd::key<runir::kr::propositional::Constant> index;
    bool value = false;

    data() = default;

    explicit data(bool value_) : index(), value(std::move(value_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"value", &data::value>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::propositional::Constant> key() const noexcept { return urd::key<runir::kr::propositional::Constant>(index); }
};

template<>
struct data<runir::kr::propositional::Input>
{
    urd::key<runir::kr::propositional::Input> index;
    runir::kr::features::InputIdentifier<runir::kr::features::BooleanTag> feature;

    data() = default;

    explicit data(runir::kr::features::InputIdentifier<runir::kr::features::BooleanTag> feature_) : index(), feature(std::move(feature_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &data::feature>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::propositional::Input> key() const noexcept { return urd::key<runir::kr::propositional::Input>(index); }
};

template<>
struct data<runir::kr::propositional::Not>
{
    urd::key<runir::kr::propositional::Not> index;
    runir::kr::propositional::Expression operand {};

    data() = default;

    explicit data(runir::kr::propositional::Expression operand_) : index(), operand(std::move(operand_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &data::operand>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::propositional::Not> key() const noexcept { return urd::key<runir::kr::propositional::Not>(index); }
};

template<runir::kr::propositional::OperatorKind O>
struct data<runir::kr::propositional::BinaryOperator<O>>
{
    urd::key<runir::kr::propositional::BinaryOperator<O>> index;
    O operation {};
    runir::kr::propositional::Expression left_operand {};
    runir::kr::propositional::Expression right_operand {};

    data() = default;

    data(O operation_, runir::kr::propositional::Expression left_operand_, runir::kr::propositional::Expression right_operand_) : index(), operation(std::move(operation_)), left_operand(std::move(left_operand_)), right_operand(std::move(right_operand_)) {}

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

    [[nodiscard]] urd::key<runir::kr::propositional::BinaryOperator<O>> key() const noexcept
    { return urd::key<runir::kr::propositional::BinaryOperator<O>>(index); }
};

}  // namespace urd

#endif
