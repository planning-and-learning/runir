// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RESET_PAIR_DATA_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RESET_PAIR_DATA_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <urd/elements/index.hpp>

namespace urd
{

/// A reset pair: the concept feature whose change resets, and the one it resets.
template<>
struct data<runir::kr::policy::ResetPair>
{
    urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>> before;
    urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>> after;

    data() = default;

    data(urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>> before_,
         urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>> after_) :
        before(before_),
        after(after_)
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"before", &data::before>, urd::field<"after", &data::after>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }
};

}  // namespace urd

#endif
