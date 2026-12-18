// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_MEASURES_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/measures/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <string_view>
#include <type_traits>
#include <urd/elements/concepts.hpp>

namespace runir::kr::measures::outputs
{

/// The categories a measure produces: a Boolean (b_nonempty) and a numerical (n_count, n_min).
using Categories = boost::mp11::mp_list<runir::kr::features::BooleanTag, runir::kr::features::NumericalTag>;

template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// A measure feature of Category over a relation feature (its operand): whether it is nonempty (a Boolean), or its
/// number of tuples (a numerical).
template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"MeasureFeature", Category::name>;
    using storage = urd::interned;
};

/// The measures a feature of Category may be: b_nonempty a Boolean, n_count and n_min a numerical.
template<OutputCategory Category>
using ExpressionTypes = std::conditional_t<std::same_as<Category, runir::kr::features::BooleanTag>,
                                           boost::mp11::mp_list<Measure<NonemptyTag>>,
                                           boost::mp11::mp_list<Measure<CountTag>, Measure<MinTag>>>;

/// The records measure features refer to besides themselves, in the hub: none (their measures are the measures repository's).
using RecordTypes = boost::mp11::mp_list<>;
}  // namespace runir::kr::measures::outputs

#endif
