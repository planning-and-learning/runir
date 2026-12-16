// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/description_logic/declarations.hpp"

#include <fmt/format.h>
#include <functional>
#include <string>
#include <urd/elements/view.hpp>
#include <utility>

// The constructor records of each family: each record's view has an fmt::formatter whose format is defined in
// src/kr/description_logic/syntax/formatter.cpp, and explicitly instantiated there for each family F with the repository C its records are
// viewed through (SemanticFamily with description_logic::Repository, grammar::GrammarFamily with
// grammar::Repository, cnf_grammar::CnfGrammarFamily with cnf_grammar::Repository) and each of
// F's constructor tags.

namespace runir::kr::description_logic
{
/// Selects a constructor's text without its parentheses, keyword components..., as a grammar rule writes an alternative:
/// std::pair { view, Unparenthesized {} }.
struct Unparenthesized
{
};

/// How the inputs of a category print while it lives, on this thread: the layer that binds them prints each as what
/// it is bound to, whole (an input is an invisible connector). Without one an input prints as `(<c>_input <identifier>)`.
template<CategoryTag Category>
class scoped_input_printer
{
public:
    using Print = std::function<std::string(InputIdentifier<Category>)>;

    explicit scoped_input_printer(Print print) : m_print(std::move(print)), m_previous(std::exchange(current(), &m_print)) {}

    scoped_input_printer(const scoped_input_printer&) = delete;
    scoped_input_printer& operator=(const scoped_input_printer&) = delete;
    scoped_input_printer(scoped_input_printer&&) = delete;
    scoped_input_printer& operator=(scoped_input_printer&&) = delete;

    ~scoped_input_printer() { current() = m_previous; }

    /// The innermost living printer, or none.
    static const Print* active() noexcept { return current(); }

private:
    static const Print*& current() noexcept
    {
        thread_local const Print* print = nullptr;
        return print;
    }

    Print m_print;
    const Print* m_previous;
};
}  // namespace runir::kr::description_logic

/// A concept constructor: (keyword components...), its identifying members in record order.
template<typename F, typename Tag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::Concept<F, Tag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::Concept<F, Tag>, C>& value, fmt::format_context& context) const;
};

/// A concept constructor without its parentheses: keyword components...
template<typename F, typename Tag, typename C>
struct fmt::formatter<std::pair<urd::index_view<runir::kr::description_logic::Concept<F, Tag>, C>, runir::kr::description_logic::Unparenthesized>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const std::pair<urd::index_view<runir::kr::description_logic::Concept<F, Tag>, C>, runir::kr::description_logic::Unparenthesized>& value,
                                         fmt::format_context& context) const;
};

/// A role constructor: (keyword components...), its identifying members in record order.
template<typename F, typename Tag, typename C>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::Role<F, Tag>, C>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::Role<F, Tag>, C>& value, fmt::format_context& context) const;
};

/// A role constructor without its parentheses: keyword components...
template<typename F, typename Tag, typename C>
struct fmt::formatter<std::pair<urd::index_view<runir::kr::description_logic::Role<F, Tag>, C>, runir::kr::description_logic::Unparenthesized>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const std::pair<urd::index_view<runir::kr::description_logic::Role<F, Tag>, C>, runir::kr::description_logic::Unparenthesized>& value,
                                         fmt::format_context& context) const;
};

#endif
