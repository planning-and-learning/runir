// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PARSER_DIAGNOSTICS_HPP_
#define RUNIR_KR_PARSER_DIAGNOSTICS_HPP_

#include "runir/kr/errors.hpp"
#include "runir/kr/parser/config.hpp"

#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <concepts>
#include <functional>
#include <optional>
#include <string>

namespace runir::kr::parser
{

struct DiagnosticContext
{
    std::optional<std::reference_wrapper<const ErrorHandlerType>> active;

    struct Scope
    {
        Scope(DiagnosticContext& diagnostics_, const ErrorHandlerType& error_handler) : diagnostics(diagnostics_), previous(diagnostics_.active)
        { diagnostics_.active = std::cref(error_handler); }

        ~Scope() { diagnostics.active = previous; }

        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
        Scope(Scope&&) = delete;
        Scope& operator=(Scope&&) = delete;

        DiagnosticContext& diagnostics;
        std::optional<std::reference_wrapper<const ErrorHandlerType>> previous;
    };

    static ygg::diagnostics::ParseError parse_error(const ErrorHandlerType& error_handler, const std::string& fallback, Iterator position)
    {
        auto error = ygg::diagnostics::ParseError(fallback);
        error.set_diagnostic(error_handler.diagnostic(fallback, position));
        return error;
    }

    /// The input from the start of `first` to the end of `last`; empty without an active error handler.
    [[nodiscard]] std::string source(const boost::spirit::x3::position_tagged& first, const boost::spirit::x3::position_tagged& last) const
    {
        if (!active)
            return {};
        return std::string(active->get().position_of(first).begin(), active->get().position_of(last).end());
    }

    template<std::derived_from<ygg::diagnostics::SemanticError> Error>
    [[noreturn]] void throw_at(const boost::spirit::x3::position_tagged& node, Error error) const
    {
        if (active)
            error.set_diagnostic(active->get().make_diagnostic(node, error.message()));
        throw error;
    }

    template<std::derived_from<ygg::diagnostics::SemanticError> Error>
    [[noreturn]] void throw_at(Iterator position, Error error) const
    {
        if (active)
            error.set_diagnostic(active->get().make_diagnostic(position, error.message()));
        throw error;
    }
};

}  // namespace runir::kr::parser

#endif
