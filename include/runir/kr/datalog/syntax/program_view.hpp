// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_PROGRAM_VIEW_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_PROGRAM_VIEW_HPP_

#include "runir/kr/datalog/syntax/program_data.hpp"

#include <span>
#include <string_view>
#include <urd/elements/view.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::datalog::Program, V>
{
    [[nodiscard]] auto rules() const { return member<&record_of<V>::rules>(*this); }
};

}  // namespace urd

#endif
