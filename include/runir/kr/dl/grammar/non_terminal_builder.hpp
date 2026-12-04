// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_GRAMMAR_NON_TERMINAL_BUILDER_HPP_
#define RUNIR_KR_DL_GRAMMAR_NON_TERMINAL_BUILDER_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/grammar/declarations.hpp"
#include "runir/kr/dl/grammar/non_terminal_data.hpp"
#include "runir/kr/dl/grammar/non_terminal_view.hpp"

#include <boost/mp11/list.hpp>
#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::kr::dl
{
/// The grammar family's member types in a builder read through C: its operands a child of a non-terminal or of one of
/// Category's constructors, its arguments either kind of operand, its vertices and edges a concept's and a role's.
template<typename C>
struct family_children<grammar::GrammarFamily, C>
{
    template<CategoryTag Category>
    using Operand = std::variant<urd::child<grammar::NonTerminal<Category>, C>, urd::child_variant<RecordTypes<grammar::GrammarFamily, Category>, C>>;

    using Argument = std::variant<Operand<ConceptTag>, Operand<RoleTag>>;
    using Vertex = Operand<ConceptTag>;
    using Edge = Operand<RoleTag>;
};
}  // namespace runir::kr::dl

namespace urd
{

/// The builder of NonTerminal: its record's members, each the counterpart of its record's.
template<runir::kr::dl::CategoryTag Category, typename C>
struct builder<runir::kr::dl::grammar::NonTerminal<Category>, C>
{
    urd::key<runir::kr::dl::grammar::NonTerminal<Category>> index;
    urd::flat_string name;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &builder::name>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::name> {}; }
};

}  // namespace urd

#endif
