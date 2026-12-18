// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_FORMATTER_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/record_view.hpp"

#include <fmt/format.h>
#include <string>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

// Alternate forms of the constructor records (their own formatters are declared with their views): defined in
// src/kr/description_logic/syntax/formatter.cpp.

namespace runir::kr::description_logic
{
/// Selects a constructor's text without its parentheses, keyword components...:
/// std::pair { view, Unparenthesized {} }.
struct Unparenthesized
{
};

}  // namespace runir::kr::description_logic

/// A concept constructor without its parentheses: keyword components...
template<typename F, typename Tag>
struct fmt::formatter<std::pair<urd::index_view<runir::kr::description_logic::Concept<F, Tag>, runir::kr::description_logic::Repository>,
                                runir::kr::description_logic::Unparenthesized>> : ygg::without_format_spec
{
    fmt::format_context::iterator
    format(const std::pair<urd::index_view<runir::kr::description_logic::Concept<F, Tag>, runir::kr::description_logic::Repository>,
                           runir::kr::description_logic::Unparenthesized>& value,
           fmt::format_context& context) const;
};

/// A role constructor without its parentheses: keyword components...
template<typename F, typename Tag>
struct fmt::formatter<std::pair<urd::index_view<runir::kr::description_logic::Role<F, Tag>, runir::kr::description_logic::Repository>,
                                runir::kr::description_logic::Unparenthesized>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const std::pair<urd::index_view<runir::kr::description_logic::Role<F, Tag>, runir::kr::description_logic::Repository>,
                                                         runir::kr::description_logic::Unparenthesized>& value,
                                         fmt::format_context& context) const;
};

#endif
