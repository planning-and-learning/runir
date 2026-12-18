// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/languages_semantics.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/context.hpp"
#include "runir/kr/features/semantics/evaluator.hpp"
#include "runir/kr/features/semantics/input_values.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <boost/mp11.hpp>
#include <optional>
#include <utility>
#include <variant>

namespace runir::kr::features
{

/// A feature read in a context (docs/evaluation/joint-evaluation.rst): the inputs of its concrete feature are bound
/// first, each to its bound feature's read in the same context (once per context), then its unit is read in its
/// language's units.
template<tyr::TaskKind Kind, FeatureTag Category, typename R>
Read<Category> read(urd::index_view<Feature<Category>, R> feature, const Context<Kind>& context)
{
    context.enter();
    return std::visit(
        [&](auto concrete) -> Read<Category>
        {
            constexpr auto position = language_position<typename decltype(concrete)::value_type>;
            for_each_input(concrete,
                           [&](auto input)
                           {
                               if (bound(input, context))
                                   return;
                               auto bound_read = read<Kind>(input.feature(), context);
                               bind_input(input, std::move(bound_read.value), std::move(bound_read.change), context);
                           });
            auto language_context =
                std::visit([&](auto* evaluator)
                           { return UnitContext<boost::mp11::mp_at_c<LanguageUnits, position>, Kind> { evaluator->template units<position>(), context }; },
                           context.evaluator());
            return read_feature<Kind, Category>(concrete, language_context);
        },
        feature.variant());
}

/// A feature's value in a context.
template<tyr::TaskKind Kind, FeatureTag Category, typename R>
Value<Category> evaluate(urd::index_view<Feature<Category>, R> feature, const Context<Kind>& context)
{ return read<Kind>(feature, context).value; }

/// A feature's change from the evaluator's previous context into this one, where it is known.
template<tyr::TaskKind Kind, FeatureTag Category, typename R>
std::optional<Change<Category>> change(urd::index_view<Feature<Category>, R> feature, const Context<Kind>& context)
{ return read<Kind>(feature, context).change; }

}  // namespace runir::kr::features

#endif
