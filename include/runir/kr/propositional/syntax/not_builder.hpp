// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_NOT_BUILDER_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_NOT_BUILDER_HPP_

#include "runir/kr/propositional/inputs/syntax/input_builder.hpp"
#include "runir/kr/propositional/syntax/not_data.hpp"
#include "runir/kr/propositional/syntax/not_view.hpp"

#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/children.hpp>

namespace urd
{

template<typename C>
struct builder<runir::kr::propositional::Not, C>
{
    urd::key<runir::kr::propositional::Not> index;
    urd::child_variant<runir::kr::propositional::ExpressionTypes, C> operand;
    bool is_static {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>, urd::field<"is_static", &builder::is_static>> {}; }
};

}  // namespace urd

#endif
