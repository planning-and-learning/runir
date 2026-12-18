// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_PROGRAM_BUILDER_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_PROGRAM_BUILDER_HPP_

#include "runir/kr/datalog/syntax/program_data.hpp"
#include "runir/kr/datalog/syntax/program_view.hpp"
#include "runir/kr/datalog/syntax/rule_builder.hpp"

#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace urd
{

/// The builder of Program: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::datalog::Program, C>
{
    urd::key<runir::kr::datalog::Program> index;
    urd::Store<urd::sequence<urd::child<runir::kr::datalog::Rule, C>>> rules;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"rules", &builder::rules>> {}; }
};

}  // namespace urd

#endif
