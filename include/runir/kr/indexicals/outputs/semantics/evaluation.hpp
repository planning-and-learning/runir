// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_INDEXICALS_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/semantics/relations.hpp"
#include "runir/kr/relational/semantics/incremental/delta.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <boost/mp11.hpp>
#include <urd/repr/maps/flat_map.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/store.hpp>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::indexicals::outputs
{

namespace detail
{

[[noreturn]] void throw_unbound_register(std::size_t index, std::size_t count);
[[noreturn]] void throw_unbound_argument(std::size_t index, std::size_t count);
[[noreturn]] void throw_unbound_indexicals();

}  // namespace detail

/// A value as a change entry keeps it: a bool or a number as it is, a relation copied (its value is read from a
/// context's row of values, which the next state replaces).
template<runir::kr::features::FeatureTag Category>
struct Kept
{
    using type = runir::kr::features::Value<Category>;
};

template<>
struct Kept<runir::kr::features::RelationTag>
{
    using type = urd::handle<ygg::FreeScratchRelation>;
};

/// The values indexical features had in the states a context kind (source or target) entered, by epoch: a feature's
/// change into a state is exact where its value of the epoch before is known.
class Changes
{
public:

    template<runir::kr::features::FeatureTag Category>
    struct Entry
    {
        std::uint64_t epoch = 0;  ///< The epoch `value` is of; 0 if none.
        bool exact = false;       ///< `delta` holds the change into `epoch` from the epoch before.
        std::optional<typename Kept<Category>::type> value;
        std::optional<runir::kr::features::incremental::Delta<Category>> delta;  ///< Made when first exact (a relation's rows drawn then).
    };

    /// A new state entered: its epoch.
    std::uint64_t enter() noexcept { return ++m_epoch; }

    /// No change into the next state is exact (another invocation).
    void invalidate() noexcept { m_epoch += 2; }

    template<runir::kr::features::FeatureTag Category>
    Entry<Category>& entry(urd::index<ConcreteFeature<Category>> feature)
    {
        auto& entries = std::get<boost::mp11::mp_find<runir::kr::features::FeatureCategories, Category>::value>(m_entries);
        return entries.emplace(feature, Entry<Category> {}).first->second;
    }

private:
    template<runir::kr::features::FeatureTag Category>
    using Entries = urd::Store<urd::map<urd::index<ConcreteFeature<Category>>, Entry<Category>>>;

    boost::mp11::mp_apply<std::tuple, boost::mp11::mp_transform<Entries, runir::kr::features::FeatureCategories>> m_entries;
    std::uint64_t m_epoch = 0;
};

/// What indexical features read in a state: a module's call arguments and registers (rows of values), absent outside a
/// module. A relation argument's value is a relation interned in the task's value repository; a register's is read
/// into a scratch relation of the context's (one tuple, or none while it is unbound), which lives as long as it does.
class Context
{
    runir::kr::features::ValueRepository* m_repository = nullptr;
    runir::kr::features::ValueBuilder* m_builder = nullptr;
    ygg::uint_t m_num_objects = 0;
    std::optional<runir::kr::features::ValueRowView> m_arguments;
    std::optional<runir::kr::features::ValueRowRead> m_registers;
    Changes* m_changes = nullptr;
    std::uint64_t m_epoch = 0;
    /// The relations registers were read into, by their first column (a register's value is the same throughout).
    mutable urd::Store<urd::map<std::size_t, urd::handle<ygg::FreeScratchRelation>>> m_register_values;

public:
    /// Outside a module: evaluating a register or an argument throws.
    Context() = default;
    /// Move-only: it owns the scratch relations of the registers it has read.
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    Context(Context&&) = default;
    Context& operator=(Context&&) = default;

    /// A module's arguments, and its registers as read (a view, or a builder's child resolved), in a state of a task.
    template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S, urd::ReadsAs<runir::kr::features::ValueRow> R>
    Context(runir::kr::TaskContext<Kind>& task_context,
            const S& state,
            runir::kr::features::ValueRowView arguments,
            const R& registers,
            Changes* changes = nullptr) :
        m_repository(task_context.value_repository.get()),
        m_builder(&task_context.value_builder),
        m_num_objects(static_cast<ygg::uint_t>(state.context().task()->task().num_objects())),
        m_arguments(arguments),
        m_registers(urd::visit_view(registers, [](const auto& form) -> runir::kr::features::ValueRowRead { return form; })),
        m_changes(changes),
        m_epoch(changes ? changes->enter() : 0)
    {
    }

    /// The changes of the context kind it was made for, and its state's epoch; none for a call's context.
    [[nodiscard]] Changes* changes() const noexcept { return m_changes; }
    [[nodiscard]] std::uint64_t epoch() const noexcept { return m_epoch; }

    [[nodiscard]] runir::kr::features::ValueRepository& repository() const noexcept { return *m_repository; }
    [[nodiscard]] runir::kr::features::ValueBuilder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] ygg::uint_t num_objects() const noexcept { return m_num_objects; }

    [[nodiscard]] runir::kr::features::ValueRowView arguments() const
    {
        if (!m_arguments)
            detail::throw_unbound_indexicals();
        return *m_arguments;
    }

    [[nodiscard]] const runir::kr::features::ValueRowRead& registers() const
    {
        if (!m_registers)
            detail::throw_unbound_indexicals();
        return *m_registers;
    }

    /// The value of the register of `arity` whose bound flag is column `column`: its tuple, or none while it is unbound.
    [[nodiscard]] ygg::FreeRelationBuilderView register_value(std::size_t column, std::size_t arity) const
    {
        const auto found = m_register_values.find(column);
        if (found != m_register_values.end())
            return found->second->view();
        auto relation = m_builder->scratch_relations().draw(runir::kr::features::relation_columns(arity));
        urd::visit_view(registers(),
                        [&](const auto& row)
                        {
                            const auto count = static_cast<std::size_t>(std::ranges::size(row.values()));
                            if (column + arity >= count)
                                detail::throw_unbound_register(column, count);
                            if (!runir::kr::features::register_bound(row, column))
                                return;
                            auto tuple = urd::Store<urd::sequence<ygg::Value>>();
                            for (std::size_t i = 0; i < arity; ++i)
                                tuple.push_back(row.value(column + 1 + i));
                            relation->insert(tuple);
                        });
        return m_register_values.emplace(column, std::move(relation)).first->second->view();
    }
};

/// An indexical feature's value: its register's or its call argument's.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C>
runir::kr::features::Value<FeatureTag> evaluate(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, const Context& context)
{
    return std::visit(
        [&](auto reference) -> runir::kr::features::Value<FeatureTag>
        {
            using Reference = typename decltype(reference)::value_type;
            using Category = category_of_t<Reference>;
            if constexpr (std::same_as<Reference, Register>)
                return context.register_value(static_cast<std::size_t>(ygg::uint_t(reference.identifier().value)), reference.arity());
            else
            {
                const auto arguments = context.arguments();
                const auto column = static_cast<std::size_t>(ygg::uint_t(reference.identifier().value));
                const auto count = static_cast<std::size_t>(std::ranges::size(arguments.values()));
                if (column >= count)
                    detail::throw_unbound_argument(column, count);
                if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
                    return runir::kr::features::relation_value(context.repository(),
                                                               runir::kr::features::RelationIdentifier(arguments.template get<ygg::uint_t>(column)));
                else
                    return arguments.template get<runir::kr::features::Value<Category>>(column);
            }
        },
        feature.reference());
}

namespace detail
{
/// The rows of `before` not in `after` (removed), and those of `after` not in `before` (added).
inline void assign_change(runir::kr::features::incremental::Delta<runir::kr::features::RelationTag>& delta,
                          const runir::kr::features::Value<runir::kr::features::RelationTag>& before,
                          const runir::kr::features::Value<runir::kr::features::RelationTag>& after)
{
    delta.clear();
    const auto difference =
        [](const runir::kr::features::Value<runir::kr::features::RelationTag>& from, const runir::kr::features::Value<runir::kr::features::RelationTag>& without, ygg::FreeScratchRelation& into)
    {
        runir::kr::features::for_each_tuple(from,
                                            [&](const auto& values)
                                            {
                                                if (!runir::kr::features::contains_tuple(without, values))
                                                    into.insert(values);
                                                return true;
                                            });
    };
    difference(before, after, *delta.removed);
    difference(after, before, *delta.added);
}

/// `value` copied into `kept` (its rows replaced).
inline void keep(ygg::FreeScratchRelation& kept, const runir::kr::features::Value<runir::kr::features::RelationTag>& value)
{
    kept.clear();
    runir::kr::features::for_each_tuple(value,
                                        [&](const auto& values)
                                        {
                                            kept.insert(values);
                                            return true;
                                        });
}
}  // namespace detail

/// An indexical feature's change into the context's state: the difference of its values in this state and the one its
/// context kind entered before (registers hold one element, arguments stay within an invocation); none in a call's
/// context or where the value before is unknown.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C>
std::optional<runir::kr::features::Change<FeatureTag>> change(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, const Context& context)
{
    if (!context.changes())
        return std::nullopt;
    auto& entry = context.changes()->entry<FeatureTag>(feature.index());
    if (entry.epoch != context.epoch())
    {
        const auto current = evaluate<Kind>(feature, context);
        entry.exact = entry.value.has_value() && entry.epoch + 1 == context.epoch();
        if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
        {
            const auto arity = std::visit([](auto reference) { return std::size_t(reference.arity()); }, feature.reference());
            if (entry.exact)
            {
                if (!entry.delta)
                    entry.delta.emplace(context.builder().scratch_relations(), runir::kr::features::relation_columns(arity));
                detail::assign_change(*entry.delta, runir::kr::features::Value<FeatureTag>((*entry.value)->view()), current);
            }
            if (!entry.value)
                entry.value.emplace(context.builder().scratch_relations().draw(runir::kr::features::relation_columns(arity)));
            detail::keep(**entry.value, current);
        }
        else
        {
            if (entry.exact)
                entry.delta.emplace().changed = *entry.value != current;
            entry.value = current;
        }
        entry.epoch = context.epoch();
    }
    if (!entry.exact)
        return std::nullopt;
    if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
        return runir::kr::features::Change<FeatureTag>(&*entry.delta);
    else
        return *entry.delta;
}

/// The evaluation of indexical features over states: reading them needs no storage; their values in the states
/// entered before give their changes (Changes, one per context kind).
template<typename Kind, typename Mode>
class Evaluation
{
    static_assert(tyr::TaskKind<Kind> && runir::kr::features::EvaluationModeTag<Mode>);

    Changes m_source_changes;
    Changes m_target_changes;

public:
    using TaskKind = Kind;

    /// An indexical feature as a root: nothing to evaluate ahead.
    struct Root
    {
    };

    template<runir::kr::features::FeatureTag Category, typename C>
    static Root root(urd::index_view<ConcreteFeature<Category>, C>)
    { return Root {}; }

    Evaluation(runir::kr::TaskContext<Kind>&, std::span<const Root>) {}

    /// Its contexts read no inputs.
    template<typename Visit>
    void for_each_context_input(Visit&& /*visit*/) const noexcept
    {
    }

    void reset_source() noexcept {}
    void reset_target() noexcept {}
    void reset_call() noexcept {}

    void invalidate() noexcept
    {
        m_source_changes.invalidate();
        m_target_changes.invalidate();
    }
    void select(std::span<const Root>) noexcept {}

    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context make_source_context(runir::kr::TaskContext<Kind>&, const S&)
    { return Context {}; }

    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<runir::kr::features::ValueRow> A,
             urd::ReadsAs<runir::kr::features::ValueRow> R>
    Context make_source_context(runir::kr::TaskContext<Kind>& task_context, const S& state, const A& arguments, const R& registers)
    { return Context(task_context, state, urd::interned_view(arguments), registers, &m_source_changes); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<runir::kr::features::ValueRow> A,
             urd::ReadsAs<runir::kr::features::ValueRow> R>
    Context make_target_context(runir::kr::TaskContext<Kind>& task_context, const S& state, const A& arguments, const R& registers)
    { return Context(task_context, state, urd::interned_view(arguments), registers, &m_target_changes); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<runir::kr::features::ValueRow> A,
             urd::ReadsAs<runir::kr::features::ValueRow> R>
    Context make_call_context(runir::kr::TaskContext<Kind>& task_context, const S& state, const A& read_arguments, const R& registers)
    {
        const auto arguments = urd::interned_view(read_arguments);
        if (&arguments.context() != task_context.value_repository.get())
            throw std::invalid_argument("Call argument evaluation requires arguments from the selected task repository.");
        return Context(task_context, state, arguments, registers);
    }
};


/// Compiled once per task kind in src/kr/indexicals/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::indexicals::outputs

#endif
