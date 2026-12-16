// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_ADAPTORS_DECLARATIONS_HPP_
#define RUNIR_KR_PROPOSITIONAL_ADAPTORS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/propositional/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::propositional::adaptors
{

/// The categories a propositional feature has: Boolean.
using Categories = boost::mp11::mp_list<runir::kr::description_logic::BooleanTag>;

template<typename Category>
concept PropositionalCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// A propositional feature of Category: its expression, one of the propositional records (ExpressionTypes).
template<PropositionalCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"PropositionalFeature", Category::name>;
    using storage = urd::interned;
};

/// The records propositional features refer to besides themselves, in the hub: none (their expressions are the
/// propositional repository's).
using RecordTypes = boost::mp11::mp_list<>;

/// The evaluation of propositional features over states (features::ModuleEvaluation's for propositional logic).
template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::propositional::adaptors

#endif
