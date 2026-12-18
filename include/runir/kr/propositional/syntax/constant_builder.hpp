// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_CONSTANT_BUILDER_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_CONSTANT_BUILDER_HPP_

#include "runir/kr/propositional/inputs/syntax/input_builder.hpp"
#include "runir/kr/propositional/syntax/constant_data.hpp"
#include "runir/kr/propositional/syntax/constant_view.hpp"

#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/children.hpp>

namespace urd
{

template<typename C>
struct builder<runir::kr::propositional::Constant, C>
{
    urd::key<runir::kr::propositional::Constant> index;
    bool value {};
    bool is_static {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"value", &builder::value>, urd::field<"is_static", &builder::is_static>> {}; }
};

}  // namespace urd

#endif
