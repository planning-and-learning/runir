// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_ATOM_DATA_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_ATOM_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/propositional/declarations.hpp"
#include "runir/kr/propositional/inputs/syntax/input_data.hpp"

#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<typename Tag>
    requires runir::kr::propositional::is_atomic_state_tag_v<Tag>
struct data<runir::kr::propositional::Atom<Tag>>
{
    urd::key<runir::kr::propositional::Atom<Tag>> index;
    urd::index<tyr::formalism::Predicate<runir::kr::propositional::TagFactKind<Tag>>> predicate {};
    bool is_static = false;  ///< Derived before insertion (prepare_for_insert): stored, not identifying.

    data() = default;

    data(urd::index<tyr::formalism::Predicate<runir::kr::propositional::TagFactKind<Tag>>> predicate_, bool is_static_) : index(), predicate(std::move(predicate_)), is_static(is_static_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &data::predicate>, urd::field<"is_static", &data::is_static>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::propositional::Atom<Tag>> key() const noexcept { return urd::key<runir::kr::propositional::Atom<Tag>>(index); }
};

template<typename Tag>
    requires (!runir::kr::propositional::is_atomic_state_tag_v<Tag>)
struct data<runir::kr::propositional::Atom<Tag>>
{
    urd::key<runir::kr::propositional::Atom<Tag>> index;
    urd::index<tyr::formalism::Predicate<runir::kr::propositional::TagFactKind<Tag>>> predicate {};
    bool polarity = false;
    bool is_static = false;  ///< Derived before insertion (prepare_for_insert): stored, not identifying.

    data() = default;

    data(urd::index<tyr::formalism::Predicate<runir::kr::propositional::TagFactKind<Tag>>> predicate_, bool polarity_, bool is_static_) : index(), predicate(std::move(predicate_)), polarity(std::move(polarity_)), is_static(is_static_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &data::predicate>, urd::field<"polarity", &data::polarity>, urd::field<"is_static", &data::is_static>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::propositional::Atom<Tag>> key() const noexcept { return urd::key<runir::kr::propositional::Atom<Tag>>(index); }
};

}  // namespace urd

#endif
