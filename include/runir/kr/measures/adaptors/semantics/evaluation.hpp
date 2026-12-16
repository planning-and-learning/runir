// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_ADAPTORS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_MEASURES_ADAPTORS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
#include "runir/kr/features/semantics/scalars.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/measures/adaptors/declarations.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_view.hpp"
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

namespace runir::kr::measures::adaptors
{

/// Whether a set of object tuples is nonempty (b_nonempty), or its number of tuples (n_count).
template<MeasureCategory Category>
auto measure(const runir::kr::features::Value<runir::kr::features::RelationTag>& value)
{
    if constexpr (std::same_as<Category, runir::kr::description_logic::BooleanTag>)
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

/// What measure features read in a state: their values, evaluated into it on demand, and where a value is interned.
class Context
{
public:
    using State = runir::kr::features::ScalarState<runir::kr::description_logic::BooleanTag, runir::kr::description_logic::NumericalTag>;

private:
    std::shared_ptr<State> m_state;
    runir::kr::description_logic::semantics::Builder* m_builder = nullptr;
    runir::kr::description_logic::semantics::DenotationRepository* m_repository = nullptr;

public:
    Context() = default;

    /// Over a state alone: its measures are evaluated there only.
    Context(runir::kr::description_logic::semantics::Builder& builder, runir::kr::description_logic::semantics::DenotationRepository& repository) :
        Context(std::make_shared<State>(), builder, repository)
    {
    }

    Context(std::shared_ptr<State> state,
            runir::kr::description_logic::semantics::Builder& builder,
            runir::kr::description_logic::semantics::DenotationRepository& repository) :
        m_state(std::move(state)),
        m_builder(&builder),
        m_repository(&repository)
    {
    }

    /// One kind of context of an evaluation (ScalarEvaluation).
    template<tyr::TaskKind Kind, typename S>
    Context(std::shared_ptr<State> state, runir::kr::TaskContext<Kind>& task_context, const S& /*planning_state*/) :
        Context(std::move(state), task_context.description_logic_builder, *task_context.description_logic_denotation_repository)
    {
    }

    [[nodiscard]] State& state() const
    {
        if (!m_state)
            throw std::logic_error("Measure evaluation: a measure feature is read without a context.");
        return *m_state;
    }

    /// A measure evaluated into this state (bind_inputs).
    template<MeasureCategory Category>
    [[nodiscard]] const runir::kr::features::ScalarSlot<Category>& slot(urd::index<ConcreteFeature<Category>> feature) const
    {
        const auto& result = state().template slot<Category>(feature);
        if (result.epoch != m_state->epoch)
            throw std::logic_error("Measure evaluation: a measure feature is read before it is evaluated into the state.");
        return result;
    }

    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }
};

/// Whether a measure feature is evaluated into the state.
template<tyr::TaskKind Kind, MeasureCategory Category, typename C>
bool inputs_bound(urd::index_view<ConcreteFeature<Category>, C> feature, Context& language_context)
{ return language_context.state().template entered<Category>(feature.index()); }

/// Evaluates a measure feature into the state: its operand's value (`values`), measured and interned; in Delta mode
/// whether it changed from the previous state.
template<tyr::TaskKind Kind, MeasureCategory Category, typename C>
void bind_inputs(urd::index_view<ConcreteFeature<Category>, C> feature, const runir::kr::features::BoundValues& values, Context& language_context)
{
    using Denotation = runir::kr::description_logic::semantics::Denotation<Category>;
    auto& builder = language_context.builder();
    auto result = builder.template builder<Denotation>(measure<Category>(values.value(operand(feature))));
    language_context.state().template assign<Category>(feature.index(), language_context.repository().insert(*result, builder.records()).first.index());
}

/// A measure feature's value: interned.
template<tyr::TaskKind Kind, MeasureCategory Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{ return context.repository().view(context.slot(feature.index()).value); }

/// Whether a measure feature's value changed from the previous state, where it was evaluated there.
template<tyr::TaskKind Kind, MeasureCategory Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    const auto& slot = context.slot(feature.index());
    if (!slot.exact)
        return std::nullopt;
    return slot.changed;
}

/// The evaluation of measure features over states: per kind of context, each feature's value, evaluated when it is first
/// read in a state.
template<typename Kind, typename Mode>
class Evaluation : public runir::kr::features::ScalarEvaluation<Kind, Mode, Context>
{
public:
    using runir::kr::features::ScalarEvaluation<Kind, Mode, Context>::ScalarEvaluation;
};


/// Compiled once per task kind in src/kr/measures/adaptors/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::measures::adaptors

#endif
