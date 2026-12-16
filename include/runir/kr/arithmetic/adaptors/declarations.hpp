// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_ADAPTORS_DECLARATIONS_HPP_
#define RUNIR_KR_ARITHMETIC_ADAPTORS_DECLARATIONS_HPP_

#include "runir/kr/arithmetic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <string_view>
#include <type_traits>
#include <urd/elements/concepts.hpp>

namespace runir::kr::arithmetic::adaptors
{

/// The categories an arithmetic feature has: a comparison is Boolean, a constant or an operation numerical.
using Categories = boost::mp11::mp_list<runir::kr::description_logic::BooleanTag, runir::kr::description_logic::NumericalTag>;

template<typename Category>
concept ArithmeticCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// An arithmetic feature of Category: its expression, one of the arithmetic records of Category (ExpressionTypes).
template<ArithmeticCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"ArithmeticFeature", Category::name>;
    using storage = urd::interned;
};

/// The records an arithmetic feature of Category's expression is one of.
template<ArithmeticCategory Category>
using ExpressionTypes = std::conditional_t<std::same_as<Category, runir::kr::description_logic::BooleanTag>,
                                           runir::kr::arithmetic::BooleanExpressionTypes,
                                           runir::kr::arithmetic::NumericalExpressionTypes>;

/// The records arithmetic features refer to besides themselves, in the hub: none (their expressions are the arithmetic
/// repository's).
using RecordTypes = boost::mp11::mp_list<>;

/// The evaluation of arithmetic features over states (features::ModuleEvaluation's for arithmetic).
template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::arithmetic::adaptors

#endif
