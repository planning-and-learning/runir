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
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    [[nodiscard]] auto rules() const { return self().template member<&urd::record_of<V>::rules>(); }
};

}  // namespace urd

namespace runir::kr::datalog
{
using ProgramView = urd::index_view<Program, Repository>;
}  // namespace runir::kr::datalog

#endif
