// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_ROLE_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_ROLE_BUILDER_HPP_

#include "runir/kr/description_logic/syntax/role_data.hpp"

#include <optional>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Role<F, runir::kr::description_logic::UniversalTag>, C>
{
    urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::UniversalTag>> index;

    static constexpr auto fields() noexcept { return urd::Fields<> {}; }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename Tag, typename C>
    requires runir::kr::description_logic::is_atomic_state_tag_v<Tag>
struct builder<runir::kr::description_logic::Role<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Role<F, Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>> {}; }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename Tag, typename C>
    requires runir::kr::description_logic::is_atomic_goal_tag_v<Tag>
struct builder<runir::kr::description_logic::Role<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Role<F, Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;
    bool polarity;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>, urd::field<"polarity", &builder::polarity>> {}; }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::description_logic::RoleBinaryTag Tag, typename C>
struct builder<runir::kr::description_logic::Role<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Role<F, Tag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> left_operand;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> right_operand;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"left_operand", &builder::left_operand>, urd::field<"right_operand", &builder::right_operand>> {}; }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::description_logic::RoleUnaryTag Tag, typename C>
struct builder<runir::kr::description_logic::Role<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Role<F, Tag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Role<F, runir::kr::description_logic::RestrictionTag>, C>
{
    urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::RestrictionTag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> role;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::ConceptTag, C> qualifier;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"role", &builder::role>, urd::field<"qualifier", &builder::qualifier>> {}; }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Role<F, runir::kr::description_logic::IdentityTag>, C>
{
    urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::IdentityTag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::ConceptTag, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }
};

/// The builder of Role: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Role<F, runir::kr::description_logic::InputTag>, C>
{
    urd::key<runir::kr::description_logic::Role<F, runir::kr::description_logic::InputTag>> index;
    urd::child<runir::kr::description_logic::inputs::Input<runir::kr::description_logic::RoleTag>, C> input;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"input", &builder::input>> {}; }
};

}  // namespace urd

#endif
