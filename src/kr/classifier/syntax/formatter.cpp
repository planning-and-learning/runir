// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/classifier/syntax/formatter.hpp"

#include "runir/kr/dl/declarations_instantiations.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/formatter.hpp"
#include "runir/kr/classifier/syntax/classifier_view.hpp"
#include "runir/kr/policy/declarations_instantiations.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <fmt/format.h>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <variant>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace ru = runir::kr::classifier;

fmt::format_context::iterator fmt::formatter<ru::ClassifierLiteralView>::format(const ru::ClassifierLiteralView& value, fmt::format_context& context) const
{
    const auto symbol =
        std::visit([](auto feature) { return std::visit([](auto concrete) { return concrete.symbol(); }, feature.variant()); }, value.feature());
    if (value.polarity())
        return fmt::format_to(context.out(), "{}", symbol.str());
    return fmt::format_to(context.out(), "(not {})", symbol.str());
}

fmt::format_context::iterator fmt::formatter<ru::ClassifierClauseView>::format(const ru::ClassifierClauseView& value, fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "(and");
    for (auto literal : value.literals())
        out = fmt::format_to(out, " {}", literal);
    return fmt::format_to(out, ")");
}

fmt::format_context::iterator fmt::formatter<ru::ClassifierView>::format(const ru::ClassifierView& value, fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "(:classifier");
    {
        const auto deeper = urd::scoped_indent();
        out = fmt::format_to(out, "{}(:symbol {})", urd::new_line(), value.symbol());
        out = fmt::format_to(out, "{}(:features", urd::new_line());
        {
            const auto features = urd::scoped_indent();
            for (auto feature : value.features())
                out = fmt::format_to(out, "{}{}", urd::new_line(), feature);
        }
        out = fmt::format_to(out, "{})", urd::new_line());
        if (value.clauses().empty())
            out = fmt::format_to(out, "{}(:expression (or))", urd::new_line());
        else
        {
            out = fmt::format_to(out, "{}(:expression", urd::new_line());
            {
                const auto expression = urd::scoped_indent();
                out = fmt::format_to(out, "{}(or", urd::new_line());
                {
                    const auto clauses = urd::scoped_indent();
                    for (auto clause : value.clauses())
                        out = fmt::format_to(out, "{}{}", urd::new_line(), clause);
                }
                out = fmt::format_to(out, "{})", urd::new_line());
            }
            out = fmt::format_to(out, "{})", urd::new_line());
        }
    }
    return fmt::format_to(out, "{})", urd::new_line());
}
