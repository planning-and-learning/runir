// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_ADAPTORS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_INDEXICALS_ADAPTORS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/call_arguments_view.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/register_values_view.hpp"
#include "runir/kr/description_logic/semantics/register_values_view_concepts.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/description_logic/semantics/incremental/denotation_delta.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"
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

namespace runir::kr::indexicals::adaptors
{

namespace detail
{

[[noreturn]] void throw_unbound_register(std::size_t index, std::size_t count);
[[noreturn]] void throw_unbound_argument(std::size_t index, std::size_t count);
[[noreturn]] void throw_unbound_indexicals();

}  // namespace detail

/// The values indexical features had in the states a context kind (source or target) entered, by epoch: a feature's
/// change into a state is exact where its value of the epoch before is known.
class Changes
{
public:
    template<runir::kr::features::FeatureTag Category>
    struct Entry
    {
        std::uint64_t epoch = 0;  ///< The epoch `value` is of; 0 if none.
        bool exact = false;       ///< `change` holds the change into `epoch` from the epoch before.
        std::optional<runir::kr::features::Value<Category>> value;
        runir::kr::description_logic::semantics::incremental::DenotationDelta<runir::kr::description_logic::ConceptTag> concepts;
        runir::kr::description_logic::semantics::incremental::DenotationDelta<runir::kr::description_logic::RoleTag> roles;
        bool changed = false;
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

/// What indexical features read in a state: a module's call arguments and registers, absent outside a module. A
/// register's value (an object, or a pair of objects) is read as its singleton denotation, interned in the task's
/// denotation repository, as call arguments are.
class Context
{
    runir::kr::description_logic::semantics::DenotationRepository* m_repository = nullptr;
    runir::kr::description_logic::semantics::Builder* m_builder = nullptr;
    ygg::uint_t m_num_objects = 0;
    std::optional<runir::kr::description_logic::semantics::CallArgumentsView> m_arguments;
    std::optional<runir::kr::description_logic::semantics::RegisterValuesChild> m_registers;
    Changes* m_changes = nullptr;
    std::uint64_t m_epoch = 0;

public:
    /// Outside a module: evaluating a register or an argument throws.
    Context() = default;

    /// A module's arguments, and its registers as read (a view, or a builder's child resolved), in a state of a task.
    template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S, urd::ReadsAs<runir::kr::description_logic::semantics::RegisterValues> R>
    Context(runir::kr::TaskContext<Kind>& task_context,
            const S& state,
            runir::kr::description_logic::semantics::CallArgumentsView arguments,
            const R& registers,
            Changes* changes = nullptr) :
        m_repository(task_context.description_logic_denotation_repository.get()),
        m_builder(&task_context.description_logic_builder),
        m_num_objects(static_cast<ygg::uint_t>(state.context().task()->task().num_objects())),
        m_arguments(arguments),
        m_registers(urd::visit_view(registers, [](const auto& form) -> runir::kr::description_logic::semantics::RegisterValuesChild { return form; })),
        m_changes(changes),
        m_epoch(changes ? changes->enter() : 0)
    {
    }

    /// The changes of the context kind it was made for, and its state's epoch; none for a call's context.
    [[nodiscard]] Changes* changes() const noexcept { return m_changes; }
    [[nodiscard]] std::uint64_t epoch() const noexcept { return m_epoch; }

    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }
    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] ygg::uint_t num_objects() const noexcept { return m_num_objects; }

    [[nodiscard]] runir::kr::description_logic::semantics::CallArgumentsView arguments() const
    {
        if (!m_arguments)
            detail::throw_unbound_indexicals();
        return *m_arguments;
    }

    [[nodiscard]] runir::kr::description_logic::semantics::RegisterValuesChild registers() const
    {
        if (!m_registers)
            detail::throw_unbound_indexicals();
        return *m_registers;
    }
};

/// An indexical feature reads no inputs: they are always bound.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
bool inputs_bound(urd::index_view<ConcreteFeature<Category>, C> /*feature*/, Context& /*context*/) noexcept
{ return true; }

template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
void bind_inputs(urd::index_view<ConcreteFeature<Category>, C> /*feature*/, const runir::kr::features::BoundValues& /*values*/, Context& /*context*/) noexcept
{
}

/// An indexical feature's value: its register's or its call argument's.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag FeatureTag, typename C>
runir::kr::features::Value<FeatureTag> evaluate(urd::index_view<ConcreteFeature<FeatureTag>, C> feature, const Context& context)
{
    return std::visit(
        [&](auto reference) -> runir::kr::features::Value<FeatureTag>
        {
            using Category = category_of_t<typename decltype(reference)::value_type>;
            using Result = runir::kr::description_logic::semantics::DenotationView<Category>;
            if constexpr (is_register<typename decltype(reference)::value_type>)
            {
                const auto identifier = reference.identifier();
                const auto value = urd::visit_view(context.registers(),
                                                   [identifier](const auto& registers)
                                                   {
                                                       const auto count =
                                                           static_cast<std::size_t>(std::ranges::size(registers.template values<Category>()));
                                                       if (ygg::uint_t(identifier.value) >= count)
                                                           detail::throw_unbound_register(ygg::uint_t(identifier.value), count);
                                                       return registers.at(identifier);
                                                   });
                auto result = context.builder().template builder<runir::kr::description_logic::semantics::Denotation<Category>>(context.num_objects());
                if (value)
                {
                    if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
                        result->get().set(ygg::uint_t(value.value().index().value));
                    else
                        result->get(value.value().first.index()).set(ygg::uint_t(value.value().second.index().value));
                }
                return Result(context.repository().insert(*result, context.builder().records()).first);
            }
            else
            {
                const auto values = context.arguments().template arguments<Category>();
                const auto identifier = ygg::uint_t(reference.identifier().value);
                if (identifier >= values.size())
                    detail::throw_unbound_argument(identifier, values.size());
                return Result(values[identifier]);
            }
        },
        feature.reference());
}

namespace detail
{
/// The elements of `before` not in `after`, and those of `after` not in `before`.
template<typename Delta, typename View>
void assign_change(Delta& delta, const View& before, const View& after)
{
    delta.clear();
    const auto holds = [](const View& value, const auto& element)
    {
        if constexpr (requires { element.index(); })
            return value.contains(element.index());
        else
            return value.contains(element.first.index(), element.second.index());
    };
    if (before.index() == after.index())
        return;
    for (const auto element : before.views())
        if (!holds(after, element))
            delta.removed.push_back(element);
    for (const auto element : after.views())
        if (!holds(before, element))
            delta.added.push_back(element);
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
        if (entry.exact)
        {
            if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
                std::visit(
                    [&](const auto& after)
                    {
                        using View = std::remove_cvref_t<decltype(after)>;
                        const auto& before = std::get<View>(*entry.value);
                        if constexpr (std::same_as<View, runir::kr::description_logic::semantics::DenotationView<runir::kr::description_logic::ConceptTag>>)
                            detail::assign_change(entry.concepts, before, after);
                        else if constexpr (std::same_as<View, runir::kr::description_logic::semantics::DenotationView<runir::kr::description_logic::RoleTag>>)
                            detail::assign_change(entry.roles, before, after);
                        else
                            throw std::logic_error("indexicals: a value form indexicals do not produce.");
                    },
                    current);
            else
                entry.changed = runir::kr::features::value(*entry.value) != runir::kr::features::value(current);
        }
        entry.epoch = context.epoch();
        entry.value = current;
    }
    if (!entry.exact)
        return std::nullopt;
    if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
    {
        if (std::holds_alternative<runir::kr::description_logic::semantics::DenotationView<runir::kr::description_logic::ConceptTag>>(*entry.value))
            return runir::kr::features::Change<FeatureTag>(&entry.concepts);
        return runir::kr::features::Change<FeatureTag>(&entry.roles);
    }
    else
        return entry.changed;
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

    /// Its contexts read no features when made.
    template<typename Visit>
    void for_each_context_feature(Visit&& /*visit*/) const noexcept
    {
    }

    void reset_source() noexcept {}
    void reset_target() noexcept {}

    void invalidate() noexcept
    {
        m_source_changes.invalidate();
        m_target_changes.invalidate();
    }
    void select(std::span<const Root>) noexcept {}

    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context make_source_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, const S&)
    { return Context {}; }

    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<runir::kr::description_logic::semantics::CallArguments> A,
             urd::ReadsAs<runir::kr::description_logic::semantics::RegisterValues> R>
    Context make_source_context(runir::kr::TaskContext<Kind>& task_context, const runir::kr::features::BoundValues&, const S& state, const A& arguments, const R& registers)
    { return Context(task_context, state, urd::interned_view(arguments), registers, &m_source_changes); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<runir::kr::description_logic::semantics::CallArguments> A,
             urd::ReadsAs<runir::kr::description_logic::semantics::RegisterValues> R>
    Context make_target_context(runir::kr::TaskContext<Kind>& task_context, const runir::kr::features::BoundValues&, const S& state, const A& arguments, const R& registers)
    { return Context(task_context, state, urd::interned_view(arguments), registers, &m_target_changes); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S,
             urd::ReadsAs<runir::kr::description_logic::semantics::CallArguments> A,
             urd::ReadsAs<runir::kr::description_logic::semantics::RegisterValues> R>
    Context make_call_context(runir::kr::TaskContext<Kind>& task_context, const runir::kr::features::BoundValues&, const S& state, const A& read_arguments, const R& registers)
    {
        const auto arguments = urd::interned_view(read_arguments);
        if (&arguments.context() != task_context.description_logic_denotation_repository.get())
            throw std::invalid_argument("Call argument evaluation requires arguments from the selected task repository.");
        return Context(task_context, state, arguments, registers);
    }
};


/// Compiled once per task kind in src/kr/indexicals/adaptors/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::indexicals::adaptors

#endif
