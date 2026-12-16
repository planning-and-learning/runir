// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_STATE_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_EVALUATION_STATE_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/input_values.hpp"
#include "runir/kr/features/semantics/values.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <urd/elements/index.hpp>
#include <urd/store.hpp>
#include <utility>

/// The bookkeeping of a language that evaluates its features lazily (relational, Datalog, measures, arithmetic,
/// propositional): per kind of context (a source's, a target's, a call's) one state, in which each thing it evaluates
/// carries a Stamp, and its inputs are bound once per state.
namespace runir::kr::features
{

/// When something was evaluated last (an epoch of its kind of context; 0: never), and whether its change from the
/// state before is exact.
struct Stamp
{
    std::uint64_t epoch = 0;
    bool exact = false;
};

/// One kind of context's state: the state it is in (an epoch), whether changes are kept from one state to the next
/// (Delta mode), and the inputs bound in it.
class EvaluationState
{
    InputValues m_inputs;

public:
    std::uint64_t epoch = 1;
    bool delta = false;

    /// The inputs bound in the current state.
    [[nodiscard]] InputValues& inputs() noexcept { return m_inputs; }

    /// Whether `stamp` was evaluated in the current state.
    [[nodiscard]] bool current(const Stamp& stamp) const noexcept { return stamp.epoch == epoch; }

    /// Whether `stamp` was evaluated in the previous state, with changes kept: its change into this one can be exact.
    [[nodiscard]] bool consecutive(const Stamp& stamp) const noexcept { return delta && stamp.epoch != 0 && stamp.epoch + 1 == epoch; }

    /// Marks `stamp` evaluated in the current state, its change exact or not.
    void enter(Stamp& stamp, bool exact) const noexcept
    {
        stamp.epoch = epoch;
        stamp.exact = exact;
    }

    /// The next state: no input is bound.
    void advance() noexcept
    {
        ++epoch;
        m_inputs.clear();
    }

    /// Another invocation (module, arguments, caller): nothing is kept from the previous state.
    void invalidate() noexcept
    {
        epoch += 2;
        m_inputs.clear();
    }
};

/// A Boolean or numerical feature's value in the state of its stamp, interned, and whether it changed.
template<typename Category>
struct ScalarSlot
{
    Stamp stamp;
    urd::index<runir::kr::description_logic::semantics::Denotation<Category>> value {};
    bool changed = false;  ///< Whether its value differs from the previous state's (where its stamp is exact).
};

/// A state with the Boolean and numerical features of a language (`Concrete`, its ConcreteFeature) evaluated in it, by
/// category and concrete feature.
template<template<typename> class Concrete, typename... Categories>
class ScalarState : public EvaluationState
{
    template<typename Category>
    using Slots = urd::Store<urd::map<urd::index<Concrete<Category>>, ScalarSlot<Category>>, urd::dense>;

    std::tuple<Slots<Categories>...> m_slots;

public:
    /// A feature's slot, evaluated into the current state once: its value `compute()`, interned in `repository`.
    template<typename Category, typename Compute>
    const ScalarSlot<Category>& enter(urd::index<Concrete<Category>> feature,
                                      runir::kr::description_logic::semantics::Builder& builder,
                                      runir::kr::description_logic::semantics::DenotationRepository& repository,
                                      Compute&& compute)
    {
        auto& slot = std::get<Slots<Category>>(m_slots)[feature];
        if (current(slot.stamp))
            return slot;
        auto result = builder.template builder<runir::kr::description_logic::semantics::Denotation<Category>>(compute());
        const auto value = repository.insert(*result, builder.records()).first.index();
        const auto exact = consecutive(slot.stamp);
        slot.changed = exact && value != slot.value;
        slot.value = value;
        EvaluationState::enter(slot.stamp, exact);
        return slot;
    }
};

/// A feature's value from its slot.
template<typename Category>
Value<Category> value(const ScalarSlot<Category>& slot, const runir::kr::description_logic::semantics::DenotationRepository& repository)
{ return repository.view(slot.value); }

/// A feature's change from its slot: whether its value changed, where that is known.
template<typename Category>
std::optional<Change<Category>> change(const ScalarSlot<Category>& slot)
{
    if (!slot.stamp.exact)
        return std::nullopt;
    return slot.changed;
}

/// The states of a language's three kinds of context, each shared with the contexts made over it.
template<typename State>
class KindStates
{
    std::shared_ptr<State> m_source = std::make_shared<State>();
    std::shared_ptr<State> m_target = std::make_shared<State>();
    std::shared_ptr<State> m_call = std::make_shared<State>();  ///< A call's arguments, evaluated from scratch.

public:
    /// Delta mode keeps changes from one source (target) state to the next; a call's are evaluated from scratch.
    explicit KindStates(bool delta) { m_source->delta = m_target->delta = delta; }

    [[nodiscard]] const std::shared_ptr<State>& source() const noexcept { return m_source; }
    [[nodiscard]] const std::shared_ptr<State>& target() const noexcept { return m_target; }
    [[nodiscard]] const std::shared_ptr<State>& call() const noexcept { return m_call; }

    void reset_source() noexcept { m_source->advance(); }
    void reset_target() noexcept { m_target->advance(); }
    void reset_call() noexcept { m_call->advance(); }

    void invalidate() noexcept
    {
        m_source->invalidate();
        m_target->invalidate();
        m_call->invalidate();
    }
};

}  // namespace runir::kr::features

#endif
