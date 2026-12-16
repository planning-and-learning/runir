// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_ROLE_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_ROLE_DATA_HPP_

#include "runir/kr/description_logic/syntax/concept_data.hpp"

#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<typename F>
struct data<runir::kr::description_logic::Role<F, runir::kr::description_logic::UniversalTag>>
{
    urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::UniversalTag>> index;

    data() = default;
    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::UniversalTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::UniversalTag>>(index); }
};

template<typename F, typename Tag>
    requires runir::kr::description_logic::is_atomic_state_tag_v<Tag>
struct data<runir::kr::description_logic::Role<F, Tag>>
{
    urd::key<runir::kr::description_logic::Role<F, Tag>> index;
    urd::index<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>> predicate;

    data() = default;

    explicit data(urd::index<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>> predicate_) : index(), predicate(std::move(predicate_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &data::predicate>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Role<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Role<F, Tag>>(index); }
};

template<typename F, typename Tag>
    requires runir::kr::description_logic::is_atomic_goal_tag_v<Tag>
struct data<runir::kr::description_logic::Role<F, Tag>>
{
    urd::key<runir::kr::description_logic::Role<F, Tag>> index;
    urd::index<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>> predicate;
    bool polarity = false;

    data() = default;

    data(urd::index<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>> predicate_, bool polarity_) :
        index(),
        predicate(std::move(predicate_)),
        polarity(polarity_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &data::predicate>, urd::field<"polarity", &data::polarity>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Role<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Role<F, Tag>>(index); }
};

template<typename F, runir::kr::description_logic::RoleBinaryTag Tag>
struct data<runir::kr::description_logic::Role<F, Tag>>
{
    urd::key<runir::kr::description_logic::Role<F, Tag>> index;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> left_operand;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> right_operand;

    data() = default;

    data(runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> left_operand_, runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> right_operand_) :
        index(),
        left_operand(std::move(left_operand_)),
        right_operand(std::move(right_operand_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"left_operand", &data::left_operand>, urd::field<"right_operand", &data::right_operand>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Role<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Role<F, Tag>>(index); }
};

template<typename F, runir::kr::description_logic::RoleUnaryTag Tag>
struct data<runir::kr::description_logic::Role<F, Tag>>
{
    urd::key<runir::kr::description_logic::Role<F, Tag>> index;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> operand;

    data() = default;

    explicit data(runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> operand_) : index(), operand(std::move(operand_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &data::operand>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Role<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Role<F, Tag>>(index); }
};

template<typename F>
struct data<runir::kr::description_logic::Role<F, runir::kr::description_logic::RestrictionTag>>
{
    urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::RestrictionTag>> index;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> role;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> qualifier;

    data() = default;

    data(runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> role_, runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> qualifier_) :
        index(),
        role(std::move(role_)),
        qualifier(std::move(qualifier_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"role", &data::role>, urd::field<"qualifier", &data::qualifier>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::RestrictionTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::RestrictionTag>>(index); }
};

template<typename F>
struct data<runir::kr::description_logic::Role<F, runir::kr::description_logic::IdentityTag>>
{
    urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::IdentityTag>> index;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> operand;

    data() = default;

    explicit data(runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> operand_) : index(), operand(std::move(operand_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &data::operand>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::IdentityTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::IdentityTag>>(index); }
};

template<typename F>
struct data<runir::kr::description_logic::Role<F, runir::kr::description_logic::InputTag>>
{
    urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::InputTag>> index;
    urd::index<runir::kr::description_logic::inputs::Input<runir::kr::description_logic::RoleTag>> input;

    data() = default;

    explicit data(urd::index<runir::kr::description_logic::inputs::Input<runir::kr::description_logic::RoleTag>> input_) : index(), input(input_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"input", &data::input>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::InputTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::InputTag>>(index); }
};

}  // namespace urd

#endif
