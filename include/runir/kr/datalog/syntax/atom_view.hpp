// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_ATOM_VIEW_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_ATOM_VIEW_HPP_

#include "runir/kr/datalog/syntax/atom_data.hpp"

#include <span>
#include <string_view>
#include <urd/elements/view.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::datalog::Atom, V>
{
    [[nodiscard]] auto relation() const { return member<&record_of<V>::relation>(*this); }

    [[nodiscard]] std::span<const runir::kr::datalog::Term> terms() const
    { return { member<&record_of<V>::terms>(*this).data(), member<&record_of<V>::terms>(*this).size() }; }
};

}  // namespace urd

#endif
