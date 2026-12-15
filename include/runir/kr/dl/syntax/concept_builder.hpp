// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_CONCEPT_BUILDER_HPP_
#define RUNIR_KR_DL_SYNTAX_CONCEPT_BUILDER_HPP_

#include "runir/kr/dl/syntax/concept_data.hpp"

#include <optional>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/object_builder.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::NullaryConceptTag Tag, typename C>
struct builder<runir::kr::dl::Concept<F, Tag>, C>
{
    urd::key<runir::kr::dl::Concept<F, Tag>> index;

    static constexpr auto fields() noexcept { return urd::Fields<> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename Tag, typename C>
    requires runir::kr::dl::is_atomic_state_tag_v<Tag>
struct builder<runir::kr::dl::Concept<F, Tag>, C>
{
    urd::key<runir::kr::dl::Concept<F, Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::dl::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename Tag, typename C>
    requires runir::kr::dl::is_atomic_goal_tag_v<Tag>
struct builder<runir::kr::dl::Concept<F, Tag>, C>
{
    urd::key<runir::kr::dl::Concept<F, Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::dl::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;
    bool polarity;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>, urd::field<"polarity", &builder::polarity>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::ConceptBinaryTag Tag, typename C>
struct builder<runir::kr::dl::Concept<F, Tag>, C>
{
    urd::key<runir::kr::dl::Concept<F, Tag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::ConceptTag, C> left_operand;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::ConceptTag, C> right_operand;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"left_operand", &builder::left_operand>, urd::field<"right_operand", &builder::right_operand>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Concept<F, runir::kr::dl::NegationTag>, C>
{
    urd::key<runir::kr::dl::Concept<F, runir::kr::dl::NegationTag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::ConceptTag, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::QuantificationTag Tag, typename C>
struct builder<runir::kr::dl::Concept<F, Tag>, C>
{
    urd::key<runir::kr::dl::Concept<F, Tag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> role;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::ConceptTag, C> qualifier;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"role", &builder::role>, urd::field<"qualifier", &builder::qualifier>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::NumberRestrictionTag Tag, typename C>
struct builder<runir::kr::dl::Concept<F, Tag>, C>
{
    urd::key<runir::kr::dl::Concept<F, Tag>> index;
    ygg::uint_t n;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> role;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"n", &builder::n>, urd::field<"role", &builder::role>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::QualifiedNumberRestrictionTag Tag, typename C>
struct builder<runir::kr::dl::Concept<F, Tag>, C>
{
    urd::key<runir::kr::dl::Concept<F, Tag>> index;
    ygg::uint_t n;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> role;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::ConceptTag, C> qualifier;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"n", &builder::n>, urd::field<"role", &builder::role>, urd::field<"qualifier", &builder::qualifier>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::dl::RoleComparisonTag Tag, typename C>
struct builder<runir::kr::dl::Concept<F, Tag>, C>
{
    urd::key<runir::kr::dl::Concept<F, Tag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> left_operand;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> right_operand;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"left_operand", &builder::left_operand>, urd::field<"right_operand", &builder::right_operand>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Concept<F, runir::kr::dl::RoleFillersTag>, C>
{
    urd::key<runir::kr::dl::Concept<F, runir::kr::dl::RoleFillersTag>> index;
    runir::kr::dl::operand_child_t<F, runir::kr::dl::RoleTag, C> role;
    urd::Store<urd::sequence<urd::child<tyr::formalism::Object, ::tyr::formalism::Repository>>> objects;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"role", &builder::role>, urd::field<"objects", &builder::objects>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Concept<F, runir::kr::dl::OneOfTag>, C>
{
    urd::key<runir::kr::dl::Concept<F, runir::kr::dl::OneOfTag>> index;
    urd::Store<urd::sequence<urd::child<tyr::formalism::Object, ::tyr::formalism::Repository>>> objects;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"objects", &builder::objects>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Concept<F, runir::kr::dl::NominalTag>, C>
{
    urd::key<runir::kr::dl::Concept<F, runir::kr::dl::NominalTag>> index;
    urd::child<tyr::formalism::Object, ::tyr::formalism::Repository> object;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"object", &builder::object>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Concept<F, runir::kr::dl::RegisterTag>, C>
{
    urd::key<runir::kr::dl::Concept<F, runir::kr::dl::RegisterTag>> index;
    urd::child<runir::kr::dl::Register<runir::kr::dl::ConceptTag>, C> slot;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"slot", &builder::slot>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::dl::Concept<F, runir::kr::dl::ArgumentTag<runir::kr::dl::ConceptTag>>, C>
{
    urd::key<runir::kr::dl::Concept<F, runir::kr::dl::ArgumentTag<runir::kr::dl::ConceptTag>>> index;
    urd::child<runir::kr::dl::Argument<runir::kr::dl::ConceptTag>, C> argument;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"argument", &builder::argument>> {}; }
};

}  // namespace urd

#endif
