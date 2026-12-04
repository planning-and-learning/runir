// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_ROLE_BUILDER_HPP_
#define RUNIR_KR_DL_ROLE_BUILDER_HPP_

#include "runir/kr/dl/role_data.hpp"

#include <optional>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Role<F, runir::kr::dl::UniversalTag>, C>
{
    urd::key<runir::kr::dl::Role<F, runir::kr::dl::UniversalTag>> index;

    static constexpr auto fields() noexcept { return urd::Fields<> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename Tag, typename C>
    requires runir::kr::dl::is_atomic_state_tag_v<Tag>
struct builder<runir::kr::dl::Role<F, Tag>, C>
{
    urd::key<runir::kr::dl::Role<F, Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::dl::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename Tag, typename C>
    requires runir::kr::dl::is_atomic_goal_tag_v<Tag>
struct builder<runir::kr::dl::Role<F, Tag>, C>
{
    urd::key<runir::kr::dl::Role<F, Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::dl::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;
    bool polarity = false;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>, urd::field<"polarity", &builder::polarity>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::RoleBinaryTag Tag, typename C>
struct builder<runir::kr::dl::Role<F, Tag>, C>
{
    urd::key<runir::kr::dl::Role<F, Tag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> left_operand;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> right_operand;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"left_operand", &builder::left_operand>, urd::field<"right_operand", &builder::right_operand>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::RoleUnaryTag Tag, typename C>
struct builder<runir::kr::dl::Role<F, Tag>, C>
{
    urd::key<runir::kr::dl::Role<F, Tag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Role<F, runir::kr::dl::RestrictionTag>, C>
{
    urd::key<runir::kr::dl::Role<F, runir::kr::dl::RestrictionTag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> role;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::ConceptTag, C> qualifier;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"role", &builder::role>, urd::field<"qualifier", &builder::qualifier>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Role<F, runir::kr::dl::IdentityTag>, C>
{
    urd::key<runir::kr::dl::Role<F, runir::kr::dl::IdentityTag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::ConceptTag, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Role<F, runir::kr::dl::RegisterTag>, C>
{
    urd::key<runir::kr::dl::Role<F, runir::kr::dl::RegisterTag>> index;
    urd::child<runir::kr::dl::Register<runir::kr::dl::RoleTag>, C> slot;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"slot", &builder::slot>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Role<F, runir::kr::dl::ArgumentTag<runir::kr::dl::RoleTag>>, C>
{
    urd::key<runir::kr::dl::Role<F, runir::kr::dl::ArgumentTag<runir::kr::dl::RoleTag>>> index;
    urd::child<runir::kr::dl::Argument<runir::kr::dl::RoleTag>, C> argument;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"argument", &builder::argument>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::members_of(fields()); }
};

}  // namespace urd

#endif
