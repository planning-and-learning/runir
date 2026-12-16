// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_MEASURES_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"
#include "runir/kr/measures/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/scalars.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/measures/outputs/declarations.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <variant>

namespace runir::kr::measures::outputs
{

/// Whether a set of object tuples is nonempty (b_nonempty), or its number of tuples (n_count).
template<OutputCategory Category>
auto measure(const runir::kr::features::Value<runir::kr::features::RelationTag>& value)
{
    if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
        return !runir::kr::features::empty(value);
    else
        return std::visit(
            []<typename Form>(const Form& form) -> ygg::uint_t
            {
                if constexpr (runir::kr::features::RelationForm<Form>)
                    return ygg::to_uint_t(form.rows().size());
                else if constexpr (requires { form.value().count(); })
                    return ygg::to_uint_t(form.value().count());
                else
                    return ygg::to_uint_t(form.values().bits().storage_bits().count());
            },
            value);
}

/// The state of a kind of context of measure features: their values, by concrete feature.
using State = runir::kr::features::ScalarState<ConcreteFeature, runir::kr::features::BooleanTag, runir::kr::features::NumericalTag>;

/// What measure features read in a state.
using Context = runir::kr::features::ScalarContext<State>;

/// A measure feature evaluated into the state, once: its input's value measured.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
const runir::kr::features::ScalarSlot<Category>& enter(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    return context.state().template enter<Category>(feature.index(),
                                                    context.builder(),
                                                    context.repository(),
                                                    [&] { return measure<Category>(context.inputs().value(feature.expression().operand().identifier())); });
}

/// A measure feature's value: interned.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{ return runir::kr::features::value(enter<Kind>(feature, context), context.repository()); }

/// Whether a measure feature's value changed from the previous state, where that is known.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{ return runir::kr::features::change(enter<Kind>(feature, context)); }

/// The evaluation of measure features over states: per kind of context, each feature's value, evaluated when it is first
/// read in a state.
template<typename Kind, typename Mode>
class Evaluation : public runir::kr::features::ScalarEvaluation<Kind, Mode, Context>
{
public:
    using runir::kr::features::ScalarEvaluation<Kind, Mode, Context>::ScalarEvaluation;
};


/// Compiled once per task kind in src/kr/measures/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::measures::outputs

#endif
