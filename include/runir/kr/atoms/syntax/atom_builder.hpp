// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_SYNTAX_ATOM_BUILDER_HPP_
#define RUNIR_KR_ATOMS_SYNTAX_ATOM_BUILDER_HPP_

#include "runir/kr/atoms/syntax/atom_data.hpp"
#include "runir/kr/atoms/syntax/atom_view.hpp"

#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of a state atom: its predicate.
template<typename Tag, typename C>
    requires runir::kr::atoms::is_atomic_state_tag_v<Tag>
struct builder<runir::kr::atoms::Atom<Tag>, C>
{
    urd::key<runir::kr::atoms::Atom<Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::atoms::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;
    bool is_static {};

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"predicate", &builder::predicate>, urd::field<"is_static", &builder::is_static>> {}; }
};

/// The builder of a goal atom: its predicate and polarity.
template<typename Tag, typename C>
    requires runir::kr::atoms::is_atomic_goal_tag_v<Tag>
struct builder<runir::kr::atoms::Atom<Tag>, C>
{
    urd::key<runir::kr::atoms::Atom<Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::atoms::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;
    bool polarity {};
    bool is_static {};

    static constexpr auto fields() noexcept
    {
        return urd::
            Fields<urd::field<"predicate", &builder::predicate>, urd::field<"polarity", &builder::polarity>, urd::field<"is_static", &builder::is_static>> {};
    }
};

}  // namespace urd

#endif
