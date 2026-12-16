// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_DECLARATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::description_logic::outputs
{

/// The categories DL features have: relations (a concept or a role).
using Categories = boost::mp11::mp_list<runir::kr::features::RelationTag>;

/// Whether Category is one its features produce.
template<typename Category>
concept OutputCategory = boost::mp11::mp_contains<Categories, Category>::value;

/// A description-logic feature of Category (Relation): a concept or a role.
template<OutputCategory Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"DescriptionLogicFeature", Category::name>;
    using storage = urd::interned;
};

/// The evaluation of a module's DL features over states (features::ModuleEvaluation's for DL).
/// The records its features refer to besides its constructors (none).
using RecordTypes = boost::mp11::mp_list<>;

template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::description_logic::outputs

#endif
