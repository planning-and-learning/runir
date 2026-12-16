// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/formatter.hpp"

#include "runir/kr/description_logic/syntax/input_view.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/call_arguments_view.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/declarations_instantiations.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/description_logic/semantics/register_values_view.hpp"
#include "runir/kr/propositional/declarations.hpp"

#include <concepts>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <string_view>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <tyr/formalism/planning/formatter.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace description_logic = runir::kr::description_logic;

template<description_logic::CategoryTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::Input<Category>, description_logic::Repository>>::format(
    const urd::index_view<description_logic::Input<Category>, description_logic::Repository>& value,
    fmt::format_context& context) const
{
    if (const auto* print = description_logic::scoped_input_printer<Category>::active())
        return fmt::format_to(context.out(), "{}", (*print)(value.slot()));
    return fmt::format_to(context.out(), "({}_input {})", Category::keyword[0], value.slot().value);
}

template<description_logic::CategoryTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::Constructor<Category>, description_logic::Repository>>::format(
    const urd::index_view<description_logic::Constructor<Category>, description_logic::Repository>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", value.variant()); }

template<description_logic::ValueCategoryTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::semantics::Denotation<Category>, description_logic::semantics::DenotationRepository>>::format(
    const urd::index_view<description_logic::semantics::Denotation<Category>, description_logic::semantics::DenotationRepository>& value,
    fmt::format_context& context) const
{
    if constexpr (std::same_as<Category, description_logic::BooleanTag>)
        return fmt::format_to(context.out(), "{}", value.value() ? runir::kr::propositional::TrueTag::keyword : runir::kr::propositional::FalseTag::keyword);
    else if constexpr (std::same_as<Category, description_logic::NumericalTag>)
        return fmt::format_to(context.out(), "{}", value.value());
    else if constexpr (std::same_as<Category, description_logic::ConceptTag>)
        return fmt::format_to(context.out(), "{}{}", Category::keyword, value.value());
    else if constexpr (std::same_as<Category, description_logic::RoleTag>)
    {
        auto out = fmt::format_to(context.out(), "{}{{", Category::keyword);
        auto separator = std::string_view {};
        for (auto [source, target] : value.views())
        {
            out = fmt::format_to(out, "{}({}, {})", separator, source.index(), target.index());
            separator = ", ";
        }
        return fmt::format_to(out, "}}");
    }
    else
        static_assert(false, "unhandled DL denotation category");
}

template<description_logic::ConceptOrRoleTag Category>
fmt::format_context::iterator fmt::formatter<description_logic::semantics::DenotationWords<Category>>::format(const description_logic::semantics::DenotationWords<Category>& value,
                                                                                    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "[{}]", fmt::join(value.words, ", ")); }

// Each category (description_logic::CategoryTags).
template struct fmt::formatter<urd::index_view<description_logic::Input<description_logic::ConceptTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Input<description_logic::RoleTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Constructor<description_logic::ConceptTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Constructor<description_logic::RoleTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::semantics::Denotation<description_logic::ConceptTag>, description_logic::semantics::DenotationRepository>>;
template struct fmt::formatter<description_logic::semantics::DenotationWords<description_logic::ConceptTag>>;
template struct fmt::formatter<description_logic::semantics::DenotationWords<description_logic::RoleTag>>;
template struct fmt::formatter<urd::index_view<description_logic::semantics::Denotation<description_logic::RoleTag>, description_logic::semantics::DenotationRepository>>;
template struct fmt::formatter<urd::index_view<description_logic::semantics::Denotation<description_logic::BooleanTag>, description_logic::semantics::DenotationRepository>>;
template struct fmt::formatter<urd::index_view<description_logic::semantics::Denotation<description_logic::NumericalTag>, description_logic::semantics::DenotationRepository>>;

// The writers of runir::kr::description_logic::semantics::DenotationRepository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/description_logic/semantics/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::description_logic::semantics::DenotationRepository, 6)
