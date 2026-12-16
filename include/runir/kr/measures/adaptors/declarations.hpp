// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_ADAPTORS_DECLARATIONS_HPP_
#define RUNIR_KR_MEASURES_ADAPTORS_DECLARATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/measures/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <string_view>
#include <type_traits>
#include <urd/elements/concepts.hpp>

namespace runir::kr::measures::adaptors
{

/// The categories a measure produces: a Boolean (b_nonempty) and a numerical (n_count).
using Categories = boost::mp11::mp_list<runir::kr::description_logic::BooleanTag, runir::kr::description_logic::NumericalTag>;

template<typename Category>
concept MeasureCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// A measure feature of Category over a relation feature (its operand): whether it is nonempty (a Boolean), or its
/// number of tuples (a numerical).
template<MeasureCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"MeasureFeature", Category::name>;
    using storage = urd::interned;
};

/// The measure a feature of Category is: NonemptyTag or CountTag (its keyword).
template<MeasureCategory Category>
using MeasureTagOf = std::conditional_t<std::same_as<Category, runir::kr::description_logic::BooleanTag>, NonemptyTag, CountTag>;

/// The records measure features refer to besides themselves, in the hub: none (their measures are the measures repository's).
using RecordTypes = boost::mp11::mp_list<>;

/// The evaluation of measure features over states (features::ModuleEvaluation's for measures).
template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::measures::adaptors

#endif
