// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_INPUTS_SEMANTICS_BIND_HPP_
#define RUNIR_KR_RELATIONAL_INPUTS_SEMANTICS_BIND_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/input_values.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/relational/expression/declarations.hpp"
#include "runir/kr/relational/inputs/syntax/input_view.hpp"

#include <optional>
#include <urd/elements/view.hpp>
#include <utility>

namespace runir::kr::relational::inputs
{

/// Whether an input is bound in the state of `target` (a context, or the state a kind of contexts shares).
template<runir::kr::features::FeatureTag Category, typename C, runir::kr::features::InputTarget Target>
bool bound(urd::index_view<Input<Category>, C> input, Target& target)
{ return target.inputs().contains(input.identifier()); }

/// Binds an input in the state of `target`: its bound feature's value as it is, and its change.
template<runir::kr::features::FeatureTag Category, typename C, runir::kr::features::InputTarget Target>
void bind_input(urd::index_view<Input<Category>, C> input,
                runir::kr::features::Value<Category> value,
                std::optional<runir::kr::features::Change<Category>> change,
                Target& target)
{ target.inputs().assign(input.identifier(), std::move(value), std::move(change)); }

}  // namespace runir::kr::relational::inputs

#endif
