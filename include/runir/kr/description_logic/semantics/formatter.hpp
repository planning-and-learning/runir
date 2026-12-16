// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SEMANTICS_FORMATTER_HPP_
#define RUNIR_SEMANTICS_FORMATTER_HPP_

#include "runir/formatter.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/formatter.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"

#include <fmt/format.h>
#include <fmt/ranges.h>  // fmt::range_format_kind
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <urd/elements/view.hpp>

// The semantic records: constructors and their references through description_logic::Repository, denotations,
// registers and call arguments through semantics::DenotationRepository. Each format is defined in
// src/kr/description_logic/semantics/formatter.cpp, and explicitly instantiated there for each category.

/// A denotation is written by its formatter, not as a range of its elements.
template<runir::kr::description_logic::ValueCategoryTag Category, typename Char>
struct fmt::range_format_kind<urd::index_view<runir::kr::description_logic::semantics::Denotation<Category>, runir::kr::description_logic::semantics::DenotationRepository>, Char, void> :
    std::false_type
{
};

/// An input: what it is bound to (scoped_input_printer), else `(<c>_input <identifier>)`.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::Input<Category>, runir::kr::description_logic::Repository>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::Input<Category>, runir::kr::description_logic::Repository>& value,
                                         fmt::format_context& context) const;
};

/// A constructor of a category: the constructor record it holds.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::Constructor<Category>, runir::kr::description_logic::Repository>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::Constructor<Category>, runir::kr::description_logic::Repository>& value,
                                         fmt::format_context& context) const;
};

/// A denotation: true or false, a number, concept<bits>, or role{(source, target), ...}.
template<runir::kr::description_logic::ValueCategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::semantics::Denotation<Category>, runir::kr::description_logic::semantics::DenotationRepository>> :
    runir::detail::without_format_spec
{
    fmt::format_context::iterator
    format(const urd::index_view<runir::kr::description_logic::semantics::Denotation<Category>, runir::kr::description_logic::semantics::DenotationRepository>& value,
           fmt::format_context& context) const;
};

/// A concept's or role's values as its record holds them: its words ([5, 0]).
template<runir::kr::description_logic::ConceptOrRoleTag Category>
struct fmt::formatter<runir::kr::description_logic::semantics::DenotationWords<Category>> : runir::detail::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::description_logic::semantics::DenotationWords<Category>& value, fmt::format_context& context) const;
};

#endif
