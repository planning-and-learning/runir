// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_PROGRAM_BUILDER_HPP_
#define RUNIR_KR_POLICY_SYNTAX_PROGRAM_BUILDER_HPP_

#include "runir/kr/policy/syntax/program_data.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of Program: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::policy::Program, C>
{
    urd::key<runir::kr::policy::Program> index;
    urd::child<runir::kr::policy::Module, C> entry_mod;
    urd::Store<urd::sequence<urd::child<runir::kr::policy::Module, C>>> modules;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"entry_mod", &builder::entry_mod>, urd::field<"modules", &builder::modules>> {}; }
};

}  // namespace urd

#endif
