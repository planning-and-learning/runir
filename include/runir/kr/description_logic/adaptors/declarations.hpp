// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_DECLARATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::description_logic::adaptors
{

/// The categories DL features have: relations (a concept or a role).
using Categories = boost::mp11::mp_list<runir::kr::features::RelationTag>;

/// A description-logic feature of FeatureTag (Relation): a concept or a role.
template<typename FeatureTag>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"ConcreteFeature", FeatureTag::name>;
    using storage = urd::interned;
};

/// The evaluation of a module's DL features over states (features::ModuleEvaluation's for DL).
template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::description_logic::adaptors

#endif
