// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_INDEXICALS_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/indexicals/declarations.hpp"

#include <boost/mp11.hpp>

#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::indexicals::outputs
{

/// An indexical feature of Category: a register or a call argument, whose value the execution state supplies.
/// The categories its features produce: registers and call arguments of every category.
using Categories = runir::kr::features::FeatureCategories;

/// Whether Category is one its features produce.
template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"IndexicalFeature", Category::name>;
    using storage = urd::interned;
};

/// The registers and arguments an indexical feature of Category refers to.
template<runir::kr::features::FeatureTag Category>
using FeatureReferenceTypes = ReferenceTypes<Category>;

/// The evaluation of indexical features over states (features::ModuleEvaluation's for indexicals).
/// The records its features refer to besides the indexicals repository's (none).
using RecordTypes = boost::mp11::mp_list<>;

template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::indexicals::outputs

#endif
