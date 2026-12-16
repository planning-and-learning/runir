// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_SYNTAX_BUILDER_HPP_
#define RUNIR_KR_PROPOSITIONAL_SYNTAX_BUILDER_HPP_

#include "runir/kr/propositional/syntax/data.hpp"
#include "runir/kr/propositional/syntax/view.hpp"

#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/predicate_builder.hpp>
#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of an atom: its record's members, each the counterpart of its record's.
template<typename Tag, typename C>
struct builder<runir::kr::propositional::Atom<Tag>, C>
{
    urd::key<runir::kr::propositional::Atom<Tag>> index;
    urd::child<tyr::formalism::Predicate<runir::kr::description_logic::TagFactKind<Tag>>, ::tyr::formalism::Repository> predicate;
    bool polarity {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"predicate", &builder::predicate>, urd::field<"polarity", &builder::polarity>> {}; }
};

template<typename C>
struct builder<runir::kr::propositional::Constant, C>
{
    urd::key<runir::kr::propositional::Constant> index;
    bool value {};

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"value", &builder::value>> {}; }
};

template<typename C>
struct builder<runir::kr::propositional::Input, C>
{
    urd::key<runir::kr::propositional::Input> index;
    runir::kr::features::InputIdentifier<runir::kr::description_logic::BooleanTag> feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>> {}; }
};

template<typename C>
struct builder<runir::kr::propositional::Not, C>
{
    urd::key<runir::kr::propositional::Not> index;
    urd::child_variant<runir::kr::propositional::ExpressionTypes, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }
};

template<runir::kr::propositional::OperatorKind O, typename C>
struct builder<runir::kr::propositional::BinaryOperator<O>, C>
{
    urd::key<runir::kr::propositional::BinaryOperator<O>> index;
    O operation {};
    urd::child_variant<runir::kr::propositional::ExpressionTypes, C> left_operand;
    urd::child_variant<runir::kr::propositional::ExpressionTypes, C> right_operand;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operation", &builder::operation>,
                           urd::field<"left_operand", &builder::left_operand>,
                           urd::field<"right_operand", &builder::right_operand>> {};
    }
};

}  // namespace urd

#endif
