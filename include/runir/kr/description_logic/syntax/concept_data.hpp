// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONCEPT_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONCEPT_DATA_HPP_

#include "runir/kr/description_logic/declarations.hpp"

#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace urd
{

template<typename F, runir::kr::description_logic::NullaryConceptTag Tag>
struct data<runir::kr::description_logic::Concept<F, Tag>>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;

    data() = default;
    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Concept<F, Tag>>(index); }
};

template<typename F, typename Tag>
    requires runir::kr::description_logic::is_atomic_state_tag_v<Tag>
struct data<runir::kr::description_logic::Concept<F, Tag>>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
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

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Concept<F, Tag>>(index); }
};

template<typename F, typename Tag>
    requires runir::kr::description_logic::is_atomic_goal_tag_v<Tag>
struct data<runir::kr::description_logic::Concept<F, Tag>>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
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

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Concept<F, Tag>>(index); }
};

template<typename F, runir::kr::description_logic::ConceptBinaryTag Tag>
struct data<runir::kr::description_logic::Concept<F, Tag>>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> left_operand;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> right_operand;

    data() = default;

    data(runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> left_operand_, runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> right_operand_) :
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

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Concept<F, Tag>>(index); }
};

template<typename F>
struct data<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NegationTag>>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NegationTag>> index;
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

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NegationTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NegationTag>>(index); }
};

template<typename F, runir::kr::description_logic::QuantificationTag Tag>
struct data<runir::kr::description_logic::Concept<F, Tag>>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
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

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Concept<F, Tag>>(index); }
};

template<typename F, runir::kr::description_logic::NumberRestrictionTag Tag>
struct data<runir::kr::description_logic::Concept<F, Tag>>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    ygg::uint_t n = 0;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> role;

    data() = default;

    data(ygg::uint_t n_, runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> role_) : index(), n(n_), role(std::move(role_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"n", &data::n>, urd::field<"role", &data::role>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Concept<F, Tag>>(index); }
};

template<typename F, runir::kr::description_logic::QualifiedNumberRestrictionTag Tag>
struct data<runir::kr::description_logic::Concept<F, Tag>>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
    ygg::uint_t n = 0;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> role;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> qualifier;

    data() = default;

    data(ygg::uint_t n_, runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> role_, runir::kr::description_logic::operand_t<F, runir::kr::description_logic::ConceptTag> qualifier_) :
        index(),
        n(n_),
        role(std::move(role_)),
        qualifier(std::move(qualifier_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"n", &data::n>, urd::field<"role", &data::role>, urd::field<"qualifier", &data::qualifier>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Concept<F, Tag>>(index); }
};

template<typename F, runir::kr::description_logic::RoleComparisonTag Tag>
struct data<runir::kr::description_logic::Concept<F, Tag>>
{
    urd::key<runir::kr::description_logic::Concept<F, Tag>> index;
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

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, Tag>> key() const noexcept { return urd::key<runir::kr::description_logic::Concept<F, Tag>>(index); }
};

template<typename F>
struct data<runir::kr::description_logic::Concept<F, runir::kr::description_logic::RoleFillersTag>>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::RoleFillersTag>> index;
    runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> role;
    urd::Store<urd::sequence<urd::index<tyr::formalism::Object>>, urd::flat> objects;

    data() = default;

    data(runir::kr::description_logic::operand_t<F, runir::kr::description_logic::RoleTag> role_, urd::Store<urd::sequence<urd::index<tyr::formalism::Object>>, urd::flat> objects_) :
        index(),
        role(std::move(role_)),
        objects(std::move(objects_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"role", &data::role>, urd::field<"objects", &data::objects>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::RoleFillersTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::RoleFillersTag>>(index); }
};

template<typename F>
struct data<runir::kr::description_logic::Concept<F, runir::kr::description_logic::OneOfTag>>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::OneOfTag>> index;
    urd::Store<urd::sequence<urd::index<tyr::formalism::Object>>, urd::flat> objects;

    data() = default;

    explicit data(urd::Store<urd::sequence<urd::index<tyr::formalism::Object>>, urd::flat> objects_) : index(), objects(std::move(objects_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"objects", &data::objects>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::OneOfTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::OneOfTag>>(index); }
};

template<typename F>
struct data<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NominalTag>>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NominalTag>> index;
    urd::index<tyr::formalism::Object> object;

    data() = default;

    explicit data(urd::index<tyr::formalism::Object> object_) : index(), object(object_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"object", &data::object>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NominalTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NominalTag>>(index); }
};

template<typename F>
struct data<runir::kr::description_logic::Concept<F, runir::kr::description_logic::InputTag>>
{
    urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::InputTag>> index;
    urd::index<runir::kr::description_logic::inputs::Input<runir::kr::description_logic::ConceptTag>> input;

    data() = default;

    explicit data(urd::index<runir::kr::description_logic::inputs::Input<runir::kr::description_logic::ConceptTag>> input_) : index(), input(input_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"input", &data::input>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::InputTag>> key() const noexcept
    { return urd::key<runir::kr::description_logic::Concept<F, runir::kr::description_logic::InputTag>>(index); }
};

}  // namespace urd

#endif
