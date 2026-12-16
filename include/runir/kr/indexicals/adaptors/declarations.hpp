// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_ADAPTORS_DECLARATIONS_HPP_
#define RUNIR_KR_INDEXICALS_ADAPTORS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/indexicals/declarations.hpp"

#include <boost/mp11.hpp>

#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::indexicals::adaptors
{

/// An indexical feature of Category: a register or a call argument, whose value the execution state supplies.
template<runir::kr::features::FeatureTag Category>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"IndexicalFeature", Category::name>;
    using storage = urd::interned;
};

/// The registers and arguments an indexical feature of Category refers to: of a concept or a role (arity 1 or 2) for a
/// set of object tuples, of Category itself otherwise.
template<runir::kr::features::FeatureTag Category>
struct FeatureReferenceTypesOf
{
    using type = ReferenceTypes<Category>;
};

template<>
struct FeatureReferenceTypesOf<runir::kr::features::RelationTag>
{
    using type = boost::mp11::mp_append<ReferenceTypes<runir::kr::description_logic::ConceptTag>, ReferenceTypes<runir::kr::description_logic::RoleTag>>;
};

template<runir::kr::features::FeatureTag Category>
using FeatureReferenceTypes = typename FeatureReferenceTypesOf<Category>::type;

/// The evaluation of indexical features over states (features::ModuleEvaluation's for indexicals).
template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::indexicals::adaptors

#endif
