// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONCEPT_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONCEPT_BUILDER_HPP_

#include "runir/kr/description_logic/syntax/concept_data.hpp"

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
template<typename F, runir::kr::description_logic::NullaryConceptTag Tag, typename C>
struct builder<runir::kr::description_logic::Concept<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;

    static constexpr auto fields() noexcept { return urd::Fields<> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename Tag, typename C>
    requires runir::kr::description_logic::is_atomic_state_tag_v<Tag>
struct builder<runir::kr::description_logic::Concept<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename Tag, typename C>
    requires runir::kr::description_logic::is_atomic_goal_tag_v<Tag>
struct builder<runir::kr::description_logic::Concept<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;
    bool polarity;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>, urd::field<"polarity", &builder::polarity>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::description_logic::ConceptBinaryTag Tag, typename C>
struct builder<runir::kr::description_logic::Concept<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::ConceptTag, C> left_operand;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::ConceptTag, C> right_operand;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"left_operand", &builder::left_operand>, urd::field<"right_operand", &builder::right_operand>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NegationTag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NegationTag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::ConceptTag, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::description_logic::QuantificationTag Tag, typename C>
struct builder<runir::kr::description_logic::Concept<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> role;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::ConceptTag, C> qualifier;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"role", &builder::role>, urd::field<"qualifier", &builder::qualifier>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::description_logic::NumberRestrictionTag Tag, typename C>
struct builder<runir::kr::description_logic::Concept<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    ygg::uint_t n;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> role;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"n", &builder::n>, urd::field<"role", &builder::role>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::description_logic::QualifiedNumberRestrictionTag Tag, typename C>
struct builder<runir::kr::description_logic::Concept<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    ygg::uint_t n;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> role;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::ConceptTag, C> qualifier;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"n", &builder::n>, urd::field<"role", &builder::role>, urd::field<"qualifier", &builder::qualifier>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, runir::kr::description_logic::RoleComparisonTag Tag, typename C>
struct builder<runir::kr::description_logic::Concept<F, Tag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> left_operand;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> right_operand;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"left_operand", &builder::left_operand>, urd::field<"right_operand", &builder::right_operand>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Concept<F, runir::kr::description_logic::RoleFillersTag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::RoleFillersTag>> index;
    runir::kr::description_logic::operand_child_t<F, runir::kr::description_logic::RoleTag, C> role;
    urd::Store<urd::sequence<urd::child<tyr::formalism::Object, ::tyr::formalism::Repository>>> objects;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"role", &builder::role>, urd::field<"objects", &builder::objects>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Concept<F, runir::kr::description_logic::OneOfTag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::OneOfTag>> index;
    urd::Store<urd::sequence<urd::child<tyr::formalism::Object, ::tyr::formalism::Repository>>> objects;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"objects", &builder::objects>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NominalTag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NominalTag>> index;
    urd::child<tyr::formalism::Object, ::tyr::formalism::Repository> object;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"object", &builder::object>> {}; }
};

/// The builder of Concept: its record's members, each the counterpart of its record's.
template<typename F, typename C>
struct builder<runir::kr::description_logic::Concept<F, runir::kr::description_logic::InputTag>, C>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::InputTag>> index;
    urd::child<runir::kr::description_logic::inputs::Input<runir::kr::description_logic::ConceptTag>, C> input;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"input", &builder::input>> {}; }
};

}  // namespace urd

#endif
