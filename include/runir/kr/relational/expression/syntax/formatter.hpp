// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_FORMATTER_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/relational/expression/declarations.hpp"

#include <fmt/format.h>
#include <functional>
#include <string>
#include <utility>

// The relational expressions through relational::expression::Repository. Each format is defined in
// src/kr/relational/expression/syntax/formatter.cpp, and explicitly instantiated there for each query tag.

namespace runir::kr::relational::expression
{
/// How the inputs of a tag print while it lives, on this thread: the layer that binds them prints each as what it is
/// bound to, whole (an input is an invisible connector). Without one an input prints as `(input <feature index>)`.
template<QueryInputTag Tag>
class scoped_input_printer
{
public:
    using Print = std::function<std::string(InputIdentifier<Tag>)>;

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
}  // namespace runir::kr::relational::expression

/// A query column: its name.
template<>
struct fmt::formatter<urd::index_view<runir::kr::relational::expression::QueryColumn, runir::kr::relational::expression::Repository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::relational::expression::QueryColumn, runir::kr::relational::expression::Repository>& value,
                                         fmt::format_context& context) const;
};

/// A query: (keyword components...); a query of any kind (Query<>) as the query it holds.
template<typename Tag>
struct fmt::formatter<urd::index_view<runir::kr::relational::expression::Query<Tag>, runir::kr::relational::expression::Repository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::relational::expression::Query<Tag>, runir::kr::relational::expression::Repository>& value,
                                         fmt::format_context& context) const;
};

#endif
