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

/// The registers and arguments an indexical feature of Category refers to.
template<runir::kr::features::FeatureTag Category>
using FeatureReferenceTypes = ReferenceTypes<Category>;

/// The evaluation of indexical features over states (features::ModuleEvaluation's for indexicals).
template<typename Kind, typename Mode>
class Evaluation;

}  // namespace runir::kr::indexicals::adaptors

#endif
