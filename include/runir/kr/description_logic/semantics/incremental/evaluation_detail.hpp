// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_DETAIL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_DETAIL_HPP_

#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/relations.hpp"
#include "runir/kr/features/semantics/units.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <runir/kr/relational/semantics/incremental/delta.hpp>
#include <runir/kr/relational/semantics/operations.hpp>
#include <span>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/config.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/dense_set.hpp>
#include <urd/repr/values/sparse_set.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>
#include <yggdrasil/core/config.hpp>
#include <yggdrasil/formalism/row_view.hpp>

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// A change of a concept's or role's denotation: the rows it gained and lost.
using RelationDelta = features::incremental::Delta<features::RelationTag>;

/// Retained storage shared by constructor-specific update operations: a node's denotation (a relation of its category's
/// arity) and its change. Set each affected member to its final membership, avoiding transient deltas.
template<ConceptOrRoleTag Category>
class DenotationState
{
    urd::handle<ygg::FreeScratchRelation> m_result;
    std::optional<RelationDelta> m_delta;  ///< Drawn with its result, at its first initialization.

public:
    /// Empties it without recording changes and returns its relation for construction; drawn from `scratch` the first time.
    ygg::FreeScratchRelation& initialize(ygg::FreeScratchRelations& scratch)
    {
        if (!m_result)
        {
            m_result = draw<Category>(scratch);
            m_delta.emplace(scratch, features::relation_columns(arity_of<Category>));
        }
        m_result->clear();
        m_delta->clear();
        return *m_result;
    }

    /// A complete result copied in, its storage retained, previous changes cleared.
    template<ygg::RelationViewConcept<ygg::Schema> R>
    void assign(const R& source, ygg::FreeScratchRelations& scratch)
    { runir::kr::relational::assign(initialize(scratch), source); }

    void clear_delta() { m_delta->clear(); }

    [[nodiscard]] const RelationDelta& delta() const { return *m_delta; }

    [[nodiscard]] ygg::FreeRelationBuilderView result() const { return m_result->view(); }

    [[nodiscard]] size_t size() const { return std::ranges::size(result().rows()); }

    [[nodiscard]] bool contains(const Member<Category>& member) const { return semantics::contains(result(), member); }

    /// Update membership and record its change exactly once.
    void set(const Member<Category>& member, bool present)
    {
        if (contains(member) == present)
            return;
        const auto values = values_of(member);
        if (present)
        {
            m_result->insert(values);
            if (!m_delta->removed->erase(values))
                m_delta->added->insert(values);
        }
        else
        {
            m_result->erase(values);
            if (!m_delta->added->erase(values))
                m_delta->removed->insert(values);
        }
    }
};

/// A row being computed: a set of objects, as flags by object and the objects in the order added.
class Row
{
    urd::Store<urd::sequence<bool>> m_flags;
    urd::Store<urd::sequence<Object>> m_objects;

public:
    void initialize(ygg::uint_t num_objects)
    {
        m_flags.assign(num_objects, false);
        m_objects.clear();
        m_objects.reserve(num_objects);
    }

    void clear()
    {
        for (const auto object : m_objects)
            m_flags[object.value] = false;
        m_objects.clear();
    }

    [[nodiscard]] bool contains(Object object) const { return m_flags[object.value]; }

    void insert(Object object)
    {
        if (!m_flags[object.value])
        {
            m_flags[object.value] = true;
            m_objects.push_back(object);
        }
    }

    [[nodiscard]] const urd::Store<urd::sequence<Object>>& objects() const noexcept { return m_objects; }
};

/// A role's row of `source` brought to `row`: its targets not in `row` removed, those of `row` added (`removals` scratch).
inline void update_row(DenotationState<RoleTag>& output, Object source, const Row& row, urd::Store<urd::sequence<Object>>& removals)
{
    removals.clear();
    for_each_successor(output.result(),
                       source,
                       [&](Object target)
                       {
                           if (!row.contains(target))
                               removals.push_back(target);
                       });
    for (const auto target : removals)
        output.set(std::pair(source, target), false);
    for (const auto target : row.objects())
        output.set(std::pair(source, target), true);
}

/// A role's row of `source` written into a relation being initialized.
inline void insert_row(ygg::FreeScratchRelation& result, Object source, const Row& row)
{
    for (const auto target : row.objects())
        insert(result, std::pair(source, target));
}

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// An input: the value of the feature bound to it, brought up to date from that feature's change.
template<CategoryTag Category>
struct InputEvaluator
{
    runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> identifier;
    DenotationState<Category> value;

    explicit InputEvaluator(runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> identifier_) : identifier(identifier_) {}

    template<typename Units, tyr::TaskKind Kind>
    void initialize(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        std::visit([&](const auto& form) { value.assign(form, context.first->scratch()); }, context.second.inputs().value(identifier));
    }

    /// From its feature's change; false where that is not known (the unit is then initialized).
    template<typename Units, tyr::TaskKind Kind>
    bool update(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& change = context.second.inputs().change(identifier);
        if (!change)
            return false;
        runir::kr::features::for_each_tuple_change(*change,
                                                   [&](const auto& values, bool added)
                                                   {
                                                       const auto member = member_of<Category>(values);
                                                       if (value.contains(member) == added)
                                                           throw std::invalid_argument("Incremental DL: an input's change does not match its value.");
                                                       value.set(member, added);
                                                   });
        return true;
    }
};

template<CategoryTag Category, tyr::formalism::FactKind Fact>
struct AtomicEvaluator
{
    tyr::formalism::PredicateView<Fact> predicate;
    DenotationState<Category> value;

    explicit AtomicEvaluator(tyr::formalism::PredicateView<Fact> predicate_) : predicate(predicate_) {}

    template<typename Units, tyr::TaskKind Kind>
    void initialize(runir::kr::features::UnitContext<Units, Kind>& context)
    { semantics::detail::insert_atoms<Category>(context.second.state().atoms(predicate), value.initialize(context.first->scratch())); }

    /// From the state's atom changes of its predicate.
    template<typename Units, tyr::TaskKind Kind>
    bool update(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& changes = context.second.changes();
        if constexpr (std::same_as<Fact, tyr::formalism::FluentTag>)
            update_atoms(changes.added.fluent_atoms, changes.removed.fluent_atoms);
        else
            update_atoms(changes.added.derived_atoms, changes.removed.derived_atoms);
        return true;
    }

private:
    static Member<Category> atom_member(tyr::formalism::AtomView<tyr::GroundTag, Fact> atom)
    {
        if constexpr (std::same_as<Category, ConceptTag>)
            return semantics::detail::object_index(atom, 0);
        else
            return std::pair(semantics::detail::object_index(atom, 0), semantics::detail::object_index(atom, 1));
    }

    void update_atoms(std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> added,
                      std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> removed)
    {
        for (const auto atom : added)
            if (atom.predicate() == predicate && value.contains(atom_member(atom)))
                throw std::invalid_argument("Incremental DL: added atom is already present.");
        for (const auto atom : removed)
            if (atom.predicate() == predicate)
            {
                if (!value.contains(atom_member(atom)))
                    throw std::invalid_argument("Incremental DL: removed atom is absent.");
                value.set(atom_member(atom), false);
            }
        for (const auto atom : added)
            if (atom.predicate() == predicate)
                value.set(atom_member(atom), true);
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// The rows marked for recomputation, in the order marked.
using MarkedRows = urd::Store<urd::set<Object>, urd::dense, urd::insertion_ordered>;

struct ClosureWorkspace
{
    struct Frame
    {
        ygg::uint_t vertex;
        std::size_t next;  ///< The position of its next successor's row in the role.
        std::size_t last;  ///< One past the position of its last successor's row.
    };

    urd::Store<urd::sequence<size_t>> discovery;
    urd::Store<urd::sequence<size_t>> lowlink;
    urd::Store<urd::set<ygg::uint_t>, urd::dense> active;  ///< The vertices on active_stack.
    urd::Store<urd::sequence<Frame>> frames;
    urd::Store<urd::sequence<ygg::uint_t>> active_stack;
    urd::Store<urd::sequence<ygg::uint_t>> component;
    Row reached;

    void initialize(ygg::uint_t num_objects)
    {
        discovery.assign(num_objects, 0);
        lowlink.assign(num_objects, 0);
        active.clear();
        active.reserve(num_objects);
        frames.clear();
        frames.reserve(num_objects);
        active_stack.clear();
        active_stack.reserve(num_objects);
        component.clear();
        component.reserve(num_objects);
        reached.initialize(num_objects);
    }
};

// Iterative Tarjan SCCs (doi:10.1137/0201010), with component-wise closure reuse
// in the style of Purdom (doi:10.1007/BF01940892). Clean rows must already be final;
// dirty successor SCCs finish first. emit must immediately write each row to result
// so later components can reuse it.
template<ClosureTag Tag, std::invocable<Object, const Row&> Emit>
void evaluate_closure(Tag, ygg::FreeRelationBuilderView result, ygg::FreeRelationBuilderView role, const MarkedRows& dirty, ClosureWorkspace& scratch, Emit emit)
{
    const auto is_dirty = [&](ygg::uint_t vertex) { return dirty.contains(Object(vertex)); };
    for (const auto source : dirty)
    {
        const auto vertex = static_cast<ygg::uint_t>(source.value);
        scratch.discovery[vertex] = scratch.lowlink[vertex] = 0;
        scratch.active.erase(vertex);
    }
    scratch.frames.clear();
    scratch.active_stack.clear();
    scratch.component.clear();
    size_t index = 0;
    const auto discover = [&](ygg::uint_t vertex)
    {
        scratch.discovery[vertex] = scratch.lowlink[vertex] = ++index;
        scratch.active.insert(vertex);
        scratch.active_stack.push_back(vertex);
        const auto [first, last] = successor_positions(role, Object(vertex));
        scratch.frames.push_back({ vertex, first, last });
    };
    for (const auto source : dirty)
    {
        if (scratch.discovery[static_cast<ygg::uint_t>(source.value)])
            continue;
        discover(static_cast<ygg::uint_t>(source.value));
        while (!scratch.frames.empty())
        {
            auto& frame = scratch.frames.back();
            const auto vertex = frame.vertex;
            if (frame.next != frame.last)
            {
                const auto target = static_cast<ygg::uint_t>(target_at(role, frame.next).value);
                ++frame.next;
                if (is_dirty(target))
                {
                    if (!scratch.discovery[target])
                        discover(target);
                    else if (scratch.active.contains(target))
                        scratch.lowlink[vertex] = std::min(scratch.lowlink[vertex], scratch.discovery[target]);
                }
                continue;
            }
            scratch.frames.pop_back();
            if (!scratch.frames.empty())
            {
                const auto parent = scratch.frames.back().vertex;
                scratch.lowlink[parent] = std::min(scratch.lowlink[parent], scratch.lowlink[vertex]);
            }
            if (scratch.lowlink[vertex] != scratch.discovery[vertex])
                continue;
            scratch.component.clear();
            while (true)
            {
                const auto member = scratch.active_stack.back();
                scratch.active_stack.pop_back();
                scratch.active.erase(member);
                scratch.component.push_back(member);
                if (member == vertex)
                    break;
            }

            auto& reached = scratch.reached;
            reached.clear();
            if (std::same_as<Tag, ReflexiveTransitiveClosureTag> || scratch.component.size() > 1)
                for (const auto member : scratch.component)
                    reached.insert(Object(member));
            for (const auto member : scratch.component)
                for_each_successor(role,
                                   Object(member),
                                   [&](Object target)
                                   {
                                       if (reached.contains(target))
                                           return;
                                       reached.insert(target);
                                       // A strict singleton self-edge must not reuse its unfinished row.
                                       if (static_cast<ygg::uint_t>(target.value) != member)
                                       {
                                           assert(!is_dirty(static_cast<ygg::uint_t>(target.value))
                                                  || (scratch.discovery[target.value] && !scratch.active.contains(static_cast<ygg::uint_t>(target.value))));
                                           for_each_successor(result, target, [&](Object next) { reached.insert(next); });
                                       }
                                   });
            for (const auto member : scratch.component)
                emit(Object(member), reached);
        }
    }
}

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// Scratch shared by sequential constructor updates; no denotation owns it. The results it initializes are drawn from
/// `scratch` (the graph's).
struct SetOperationWorkspace
{
    ygg::FreeScratchRelations* scratch = nullptr;
    MarkedRows rows { urd::layer { 0 } };
    ygg::uint_t num_objects = 0;
    Row row;
    Row targets;
    urd::Store<urd::sequence<Object>> removals;
    ClosureWorkspace closure;

    void initialize(ygg::uint_t num_objects_, ygg::FreeScratchRelations& scratch_)
    {
        scratch = &scratch_;
        num_objects = num_objects_;
        rows.clear();
        rows.reserve(num_objects);
        row.initialize(num_objects);
        targets.initialize(num_objects);
        closure.initialize(num_objects);
    }

    void mark(Object source) { rows.insert(source); }

    [[nodiscard]] bool is_marked(Object source) const { return rows.contains(source); }

    void clear_rows() noexcept { rows.clear(); }

    void mark_all()
    {
        clear_rows();
        for (ygg::uint_t source = 0; source < num_objects; ++source)
            mark(Object(source));
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// Calls `function(member)` with each member of Category a change added or removed.
template<ConceptOrRoleTag Category, std::invocable<Member<Category>> Function>
void for_changed(const RelationDelta& delta, Function function)
{
    for_each_member<Category>(delta.added->view(), function);
    for_each_member<Category>(delta.removed->view(), function);
}

inline bool empty(const RelationDelta& delta)
{ return std::ranges::empty(delta.added->view().rows()) && std::ranges::empty(delta.removed->view().rows()); }

inline void mark_sources(SetOperationWorkspace& workspace, const RelationDelta& delta)
{
    for_changed<RoleTag>(delta, [&](const auto& edge) { workspace.mark(edge.first); });
}

/// Marks the sources of `role` with a target that a change touches (a concept's objects, a role's sources): one scan of
/// the role's rows.
template<ConceptOrRoleTag Category>
void mark_predecessors(SetOperationWorkspace& workspace, ygg::FreeRelationBuilderView role, const RelationDelta& delta)
{
    if (empty(delta))
        return;
    auto& targets = workspace.targets;
    targets.clear();
    for_changed<Category>(delta,
                          [&](const auto& member)
                          {
                              if constexpr (std::same_as<Category, ConceptTag>)
                                  targets.insert(member);
                              else
                                  targets.insert(member.first);
                          });
    for_each_member<RoleTag>(role,
                             [&](const auto& edge)
                             {
                                 if (targets.contains(edge.second))
                                     workspace.mark(edge.first);
                             });
}

template<std::invocable<Object, const Row&> Emit>
void evaluate_rows(RestrictionTag, ygg::FreeRelationBuilderView role, ygg::FreeRelationBuilderView concept_, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
    {
        auto& row = workspace.row;
        row.clear();
        for_each_successor(role,
                           source,
                           [&](Object target)
                           {
                               if (contains(concept_, target))
                                   row.insert(target);
                           });
        emit(source, row);
    }
}

template<QuantificationTag Tag, std::invocable<Object, bool> Emit>
void evaluate_rows(Tag, ygg::FreeRelationBuilderView role, ygg::FreeRelationBuilderView concept_, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
    {
        auto all = true;
        auto some = false;
        for_each_successor(role,
                           source,
                           [&](Object target)
                           {
                               const auto in = contains(concept_, target);
                               all = all && in;
                               some = some || in;
                           });
        emit(source, std::same_as<Tag, ValueRestrictionTag> ? all : some);
    }
}

template<NumberRestrictionTag Tag, std::invocable<Object, bool> Emit>
void evaluate_rows(Tag, ygg::FreeRelationBuilderView role, ygg::uint_t threshold, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
        emit(source, semantics::detail::satisfies<Tag>(count_successors(role, source), threshold));
}

template<QualifiedNumberRestrictionTag Tag, std::invocable<Object, bool> Emit>
void evaluate_rows(Tag, ygg::FreeRelationBuilderView role, ygg::FreeRelationBuilderView concept_, ygg::uint_t threshold, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
    {
        auto count = std::size_t { 0 };
        for_each_successor(role, source, [&](Object target) { count += contains(concept_, target) ? 1 : 0; });
        emit(source, semantics::detail::satisfies<Tag>(count, threshold));
    }
}

template<RoleComparisonTag Tag, std::invocable<Object, bool> Emit>
void evaluate_rows(Tag, ygg::FreeRelationBuilderView lhs, ygg::FreeRelationBuilderView rhs, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
        emit(source, semantics::detail::successors_included(lhs, rhs, source, std::same_as<Tag, AgreementTag>));
}

template<typename Objects, typename Emit>
    requires std::ranges::forward_range<const Objects> && std::ranges::sized_range<const Objects>
             && std::same_as<std::ranges::range_value_t<const Objects>, tyr::formalism::ObjectView>
             && std::convertible_to<std::ranges::range_reference_t<const Objects>, const tyr::formalism::ObjectView&>
             && std::invocable<Emit, Object, bool>
void evaluate_rows(RoleFillersTag, ygg::FreeRelationBuilderView role, const Objects& fillers, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
    {
        bool present = true;
        for (const auto filler : fillers)
            if (!contains(role, source, filler.index()))
            {
                present = false;
                break;
            }
        emit(source, present);
    }
}

template<std::invocable<Object, const Row&> Emit>
void evaluate_rows(CompositionTag, ygg::FreeRelationBuilderView lhs, ygg::FreeRelationBuilderView rhs, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
    {
        auto& row = workspace.row;
        row.clear();
        for_each_successor(lhs, source, [&](Object middle) { for_each_successor(rhs, middle, [&](Object target) { row.insert(target); }); });
        emit(source, row);
    }
}

template<ClosureTag Tag, std::invocable<Object, const Row&> Emit>
void evaluate_rows(Tag, ygg::FreeRelationBuilderView result, ygg::FreeRelationBuilderView role, SetOperationWorkspace& workspace, Emit emit)
{ evaluate_closure(Tag {}, result, role, workspace.rows, workspace.closure, emit); }

template<ConceptOrRoleTag Category>
void initialize_set(IntersectionTag,
                    DenotationState<Category>& output,
                    ygg::FreeRelationBuilderView lhs,
                    const RelationDelta&,
                    ygg::FreeRelationBuilderView rhs,
                    const RelationDelta&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    for_each_member<Category>(lhs,
                              [&](const auto& member)
                              {
                                  if (contains(rhs, member))
                                      insert(result, member);
                              });
}

template<ConceptOrRoleTag Category>
void update_set(IntersectionTag,
                DenotationState<Category>& output,
                ygg::FreeRelationBuilderView lhs,
                const RelationDelta& lhs_delta,
                ygg::FreeRelationBuilderView rhs,
                const RelationDelta& rhs_delta,
                SetOperationWorkspace& /*workspace*/)
{
    const auto update = [&](const Member<Category>& member) { output.set(member, contains(lhs, member) && contains(rhs, member)); };
    for_changed<Category>(lhs_delta, update);
    for_changed<Category>(rhs_delta, update);
}

template<ConceptOrRoleTag Category>
void initialize_set(UnionTag,
                    DenotationState<Category>& output,
                    ygg::FreeRelationBuilderView lhs,
                    const RelationDelta&,
                    ygg::FreeRelationBuilderView rhs,
                    const RelationDelta&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    for_each_member<Category>(lhs, [&](const auto& member) { insert(result, member); });
    for_each_member<Category>(rhs, [&](const auto& member) { insert(result, member); });
}

template<ConceptOrRoleTag Category>
void update_set(UnionTag,
                DenotationState<Category>& output,
                ygg::FreeRelationBuilderView lhs,
                const RelationDelta& lhs_delta,
                ygg::FreeRelationBuilderView rhs,
                const RelationDelta& rhs_delta,
                SetOperationWorkspace& /*workspace*/)
{
    const auto update = [&](const Member<Category>& member) { output.set(member, contains(lhs, member) || contains(rhs, member)); };
    for_changed<Category>(lhs_delta, update);
    for_changed<Category>(rhs_delta, update);
}

inline void initialize_set(NegationTag, DenotationState<ConceptTag>& output, ygg::FreeRelationBuilderView input, const RelationDelta&, SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    for (ygg::uint_t object = 0; object < workspace.num_objects; ++object)
        if (!contains(input, Object(object)))
            insert(result, Object(object));
}

inline void update_set(NegationTag, DenotationState<ConceptTag>& output, ygg::FreeRelationBuilderView input, const RelationDelta& delta, SetOperationWorkspace& /*workspace*/)
{
    for_changed<ConceptTag>(delta, [&](Object object) { output.set(object, !contains(input, object)); });
}

inline void initialize_set(ComplementTag, DenotationState<RoleTag>& output, ygg::FreeRelationBuilderView input, const RelationDelta&, SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    for (ygg::uint_t source = 0; source < workspace.num_objects; ++source)
        for (ygg::uint_t target = 0; target < workspace.num_objects; ++target)
            if (!contains(input, Object(source), Object(target)))
                insert(result, std::pair(Object(source), Object(target)));
}

inline void update_set(ComplementTag, DenotationState<RoleTag>& output, ygg::FreeRelationBuilderView input, const RelationDelta& delta, SetOperationWorkspace& /*workspace*/)
{
    for_changed<RoleTag>(delta, [&](const auto& edge) { output.set(edge, !contains(input, edge)); });
}

inline void initialize_set(InverseTag, DenotationState<RoleTag>& output, ygg::FreeRelationBuilderView input, const RelationDelta&, SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    for_each_member<RoleTag>(input, [&](const auto& edge) { insert(result, std::pair(edge.second, edge.first)); });
}

inline void update_set(InverseTag, DenotationState<RoleTag>& output, ygg::FreeRelationBuilderView input, const RelationDelta& delta, SetOperationWorkspace& /*workspace*/)
{
    for_changed<RoleTag>(delta, [&](const auto& edge) { output.set(std::pair(edge.second, edge.first), contains(input, edge)); });
}

inline void initialize_set(IdentityTag, DenotationState<RoleTag>& output, ygg::FreeRelationBuilderView input, const RelationDelta&, SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    for_each_member<ConceptTag>(input, [&](Object object) { insert(result, std::pair(object, object)); });
}

inline void update_set(IdentityTag, DenotationState<RoleTag>& output, ygg::FreeRelationBuilderView input, const RelationDelta& delta, SetOperationWorkspace& /*workspace*/)
{
    for_changed<ConceptTag>(delta, [&](Object object) { output.set(std::pair(object, object), contains(input, object)); });
}

inline void initialize_set(RestrictionTag,
                           DenotationState<RoleTag>& output,
                           ygg::FreeRelationBuilderView role,
                           const RelationDelta&,
                           ygg::FreeRelationBuilderView concept_,
                           const RelationDelta&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    workspace.mark_all();
    evaluate_rows(RestrictionTag {}, role, concept_, workspace, [&](Object source, const Row& row) { insert_row(result, source, row); });
}

inline void update_set(RestrictionTag,
                       DenotationState<RoleTag>& output,
                       ygg::FreeRelationBuilderView role,
                       const RelationDelta& role_delta,
                       ygg::FreeRelationBuilderView concept_,
                       const RelationDelta& concept_delta,
                       SetOperationWorkspace& workspace)
{
    workspace.clear_rows();
    mark_sources(workspace, role_delta);
    mark_predecessors<ConceptTag>(workspace, role, concept_delta);
    evaluate_rows(RestrictionTag {}, role, concept_, workspace, [&](Object source, const Row& row) { update_row(output, source, row, workspace.removals); });
}

template<QuantificationTag Tag>
void initialize_set(Tag,
                    DenotationState<ConceptTag>& output,
                    ygg::FreeRelationBuilderView role,
                    const RelationDelta&,
                    ygg::FreeRelationBuilderView concept_,
                    const RelationDelta&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    workspace.mark_all();
    evaluate_rows(Tag {},
                  role,
                  concept_,
                  workspace,
                  [&](Object source, bool present)
                  {
                      if (present)
                          insert(result, source);
                  });
}

template<QuantificationTag Tag>
void update_set(Tag,
                DenotationState<ConceptTag>& output,
                ygg::FreeRelationBuilderView role,
                const RelationDelta& role_delta,
                ygg::FreeRelationBuilderView concept_,
                const RelationDelta& concept_delta,
                SetOperationWorkspace& workspace)
{
    workspace.clear_rows();
    mark_sources(workspace, role_delta);
    mark_predecessors<ConceptTag>(workspace, role, concept_delta);
    evaluate_rows(Tag {}, role, concept_, workspace, [&](Object source, bool present) { output.set(source, present); });
}

template<NumberRestrictionTag Tag>
void initialize_set(Tag, DenotationState<ConceptTag>& output, ygg::FreeRelationBuilderView role, const RelationDelta&, ygg::uint_t threshold, SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    workspace.mark_all();
    evaluate_rows(Tag {},
                  role,
                  threshold,
                  workspace,
                  [&](Object source, bool present)
                  {
                      if (present)
                          insert(result, source);
                  });
}

template<NumberRestrictionTag Tag>
void update_set(Tag, DenotationState<ConceptTag>& output, ygg::FreeRelationBuilderView role, const RelationDelta& delta, ygg::uint_t threshold, SetOperationWorkspace& workspace)
{
    workspace.clear_rows();
    mark_sources(workspace, delta);
    evaluate_rows(Tag {}, role, threshold, workspace, [&](Object source, bool present) { output.set(source, present); });
}

template<QualifiedNumberRestrictionTag Tag>
void initialize_set(Tag,
                    DenotationState<ConceptTag>& output,
                    ygg::FreeRelationBuilderView role,
                    const RelationDelta&,
                    ygg::FreeRelationBuilderView concept_,
                    const RelationDelta&,
                    ygg::uint_t threshold,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    workspace.mark_all();
    evaluate_rows(Tag {},
                  role,
                  concept_,
                  threshold,
                  workspace,
                  [&](Object source, bool present)
                  {
                      if (present)
                          insert(result, source);
                  });
}

template<QualifiedNumberRestrictionTag Tag>
void update_set(Tag,
                DenotationState<ConceptTag>& output,
                ygg::FreeRelationBuilderView role,
                const RelationDelta& role_delta,
                ygg::FreeRelationBuilderView concept_,
                const RelationDelta& concept_delta,
                ygg::uint_t threshold,
                SetOperationWorkspace& workspace)
{
    workspace.clear_rows();
    mark_sources(workspace, role_delta);
    mark_predecessors<ConceptTag>(workspace, role, concept_delta);
    evaluate_rows(Tag {}, role, concept_, threshold, workspace, [&](Object source, bool present) { output.set(source, present); });
}

template<RoleComparisonTag Tag>
void initialize_set(Tag,
                    DenotationState<ConceptTag>& output,
                    ygg::FreeRelationBuilderView lhs,
                    const RelationDelta&,
                    ygg::FreeRelationBuilderView rhs,
                    const RelationDelta&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    workspace.mark_all();
    evaluate_rows(Tag {},
                  lhs,
                  rhs,
                  workspace,
                  [&](Object source, bool present)
                  {
                      if (present)
                          insert(result, source);
                  });
}

template<RoleComparisonTag Tag>
void update_set(Tag,
                DenotationState<ConceptTag>& output,
                ygg::FreeRelationBuilderView lhs,
                const RelationDelta& lhs_delta,
                ygg::FreeRelationBuilderView rhs,
                const RelationDelta& rhs_delta,
                SetOperationWorkspace& workspace)
{
    workspace.clear_rows();
    mark_sources(workspace, lhs_delta);
    mark_sources(workspace, rhs_delta);
    evaluate_rows(Tag {}, lhs, rhs, workspace, [&](Object source, bool present) { output.set(source, present); });
}

template<typename Objects>
    requires std::ranges::forward_range<const Objects> && std::ranges::sized_range<const Objects>
             && std::same_as<std::ranges::range_value_t<const Objects>, tyr::formalism::ObjectView>
             && std::convertible_to<std::ranges::range_reference_t<const Objects>, const tyr::formalism::ObjectView&>
void initialize_set(RoleFillersTag, DenotationState<ConceptTag>& output, ygg::FreeRelationBuilderView role, const RelationDelta&, const Objects& fillers, SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    workspace.mark_all();
    evaluate_rows(RoleFillersTag {},
                  role,
                  fillers,
                  workspace,
                  [&](Object source, bool present)
                  {
                      if (present)
                          insert(result, source);
                  });
}

template<typename Objects>
    requires std::ranges::forward_range<const Objects> && std::ranges::sized_range<const Objects>
             && std::same_as<std::ranges::range_value_t<const Objects>, tyr::formalism::ObjectView>
             && std::convertible_to<std::ranges::range_reference_t<const Objects>, const tyr::formalism::ObjectView&>
void update_set(RoleFillersTag, DenotationState<ConceptTag>& output, ygg::FreeRelationBuilderView role, const RelationDelta& delta, const Objects& fillers, SetOperationWorkspace& workspace)
{
    workspace.clear_rows();
    mark_sources(workspace, delta);
    evaluate_rows(RoleFillersTag {}, role, fillers, workspace, [&](Object source, bool present) { output.set(source, present); });
}

inline void initialize_set(CompositionTag,
                           DenotationState<RoleTag>& output,
                           ygg::FreeRelationBuilderView lhs,
                           const RelationDelta&,
                           ygg::FreeRelationBuilderView rhs,
                           const RelationDelta&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    workspace.mark_all();
    evaluate_rows(CompositionTag {}, lhs, rhs, workspace, [&](Object source, const Row& row) { insert_row(result, source, row); });
}

inline void update_set(CompositionTag,
                       DenotationState<RoleTag>& output,
                       ygg::FreeRelationBuilderView lhs,
                       const RelationDelta& lhs_delta,
                       ygg::FreeRelationBuilderView rhs,
                       const RelationDelta& rhs_delta,
                       SetOperationWorkspace& workspace)
{
    workspace.clear_rows();
    mark_sources(workspace, lhs_delta);
    mark_predecessors<RoleTag>(workspace, lhs, rhs_delta);
    // ponytail: affected rows are rebuilt; retain witness counts if dense rows dominate profiling.
    evaluate_rows(CompositionTag {}, lhs, rhs, workspace, [&](Object source, const Row& row) { update_row(output, source, row, workspace.removals); });
}

template<ClosureTag Tag>
void initialize_set(Tag, DenotationState<RoleTag>& output, ygg::FreeRelationBuilderView role, const RelationDelta&, SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(*workspace.scratch);
    workspace.mark_all();
    evaluate_rows(Tag {}, output.result(), role, workspace, [&](Object source, const Row& row) { insert_row(result, source, row); });
}

template<ClosureTag Tag>
void update_set(Tag, DenotationState<RoleTag>& output, ygg::FreeRelationBuilderView role, const RelationDelta& delta, SetOperationWorkspace& workspace)
{
    workspace.clear_rows();
    // Read all dirty predecessors from the old closure before modifying it.
    mark_sources(workspace, delta);
    mark_predecessors<RoleTag>(workspace, output.result(), delta);
    evaluate_rows(Tag {}, output.result(), role, workspace, [&](Object source, const Row& row) { update_row(output, source, row, workspace.removals); });
}

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// An operand's unit, evaluated in the context first (docs: context.read(key)).
template<CategoryTag Category, typename Units, tyr::TaskKind Kind>
const auto& operand(runir::kr::features::UnitContext<Units, Kind>& context, ConstructorView<Category> key)
{ return runir::kr::features::read<Category>(context, key).unit; }

/// An evaluator's set operation workspace, initialized over the state's objects on first use (its results drawn from
/// the units' scratch).
template<typename Units, tyr::TaskKind Kind>
SetOperationWorkspace& prepared(SetOperationWorkspace& workspace, runir::kr::features::UnitContext<Units, Kind>& context)
{
    if (workspace.scratch == nullptr)
        workspace.initialize(static_cast<ygg::uint_t>(context.second.state().context().task()->task().num_objects()), context.first->scratch());
    return workspace;
}

struct FillersEvaluator
{
    ConstructorView<RoleTag> role;
    ConceptView<RoleFillersTag> expression;
    DenotationState<ConceptTag> value;
    SetOperationWorkspace workspace;

    FillersEvaluator(ConstructorView<RoleTag> role_, ConceptView<RoleFillersTag> expression_) : role(role_), expression(expression_) {}

    template<typename Units, tyr::TaskKind Kind>
    void initialize(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& input = operand(context, role);
        initialize_set(RoleFillersTag {}, value, input.result(), input.delta(), expression.objects(), prepared(workspace, context));
    }

    template<typename Units, tyr::TaskKind Kind>
    bool update(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& input = operand(context, role);
        update_set(RoleFillersTag {}, value, input.result(), input.delta(), expression.objects(), prepared(workspace, context));
        return true;
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

template<typename Tag>
struct NumberRestrictionEvaluator
{
    ConstructorView<RoleTag> role;
    ygg::uint_t threshold;
    DenotationState<ConceptTag> value;
    SetOperationWorkspace workspace;

    NumberRestrictionEvaluator(ConstructorView<RoleTag> role_, ygg::uint_t threshold_) : role(role_), threshold(threshold_) {}

    template<typename Units, tyr::TaskKind Kind>
    void initialize(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& input = operand(context, role);
        initialize_set(Tag {}, value, input.result(), input.delta(), threshold, prepared(workspace, context));
    }

    template<typename Units, tyr::TaskKind Kind>
    bool update(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& input = operand(context, role);
        update_set(Tag {}, value, input.result(), input.delta(), threshold, prepared(workspace, context));
        return true;
    }
};

template<typename Tag>
struct QualifiedNumberRestrictionEvaluator
{
    ConstructorView<RoleTag> role;
    ConstructorView<ConceptTag> qualifier;
    ygg::uint_t threshold;
    DenotationState<ConceptTag> value;
    SetOperationWorkspace workspace;

    QualifiedNumberRestrictionEvaluator(ConstructorView<RoleTag> role_, ConstructorView<ConceptTag> qualifier_, ygg::uint_t threshold_) :
        role(role_),
        qualifier(qualifier_),
        threshold(threshold_)
    {
    }

    template<typename Units, tyr::TaskKind Kind>
    void initialize(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& lhs = operand(context, role);
        const auto& rhs = operand(context, qualifier);
        initialize_set(Tag {}, value, lhs.result(), lhs.delta(), rhs.result(), rhs.delta(), threshold, prepared(workspace, context));
    }

    template<typename Units, tyr::TaskKind Kind>
    bool update(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& lhs = operand(context, role);
        const auto& rhs = operand(context, qualifier);
        update_set(Tag {}, value, lhs.result(), lhs.delta(), rhs.result(), rhs.delta(), threshold, prepared(workspace, context));
        return true;
    }
};

template<CategoryTag Category, typename Tag, ConceptOrRoleTag Input>
struct UnarySetEvaluator
{
    ConstructorView<Input> child;
    DenotationState<Category> value;
    SetOperationWorkspace workspace;

    explicit UnarySetEvaluator(ConstructorView<Input> child_) : child(child_) {}

    template<typename Units, tyr::TaskKind Kind>
    void initialize(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& input = operand(context, child);
        initialize_set(Tag {}, value, input.result(), input.delta(), prepared(workspace, context));
    }

    template<typename Units, tyr::TaskKind Kind>
    bool update(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& input = operand(context, child);
        update_set(Tag {}, value, input.result(), input.delta(), prepared(workspace, context));
        return true;
    }
};

template<CategoryTag Category, typename Tag, ConceptOrRoleTag Left, ConceptOrRoleTag Right>
struct BinarySetEvaluator
{
    ConstructorView<Left> lhs;
    ConstructorView<Right> rhs;
    DenotationState<Category> value;
    SetOperationWorkspace workspace;

    BinarySetEvaluator(ConstructorView<Left> lhs_, ConstructorView<Right> rhs_) : lhs(lhs_), rhs(rhs_) {}

    template<typename Units, tyr::TaskKind Kind>
    void initialize(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& left = operand(context, lhs);
        const auto& right = operand(context, rhs);
        initialize_set(Tag {}, value, left.result(), left.delta(), right.result(), right.delta(), prepared(workspace, context));
    }

    template<typename Units, tyr::TaskKind Kind>
    bool update(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        const auto& left = operand(context, lhs);
        const auto& right = operand(context, rhs);
        update_set(Tag {}, value, left.result(), left.delta(), right.result(), right.delta(), prepared(workspace, context));
        return true;
    }
};

/// A static constructor: denoted once, from the state and its operands' units (static too).
template<CategoryTag Category>
struct StaticEvaluator
{
    ConstructorView<Category> expression;
    DenotationState<Category> value;

    explicit StaticEvaluator(ConstructorView<Category> expression_) : expression(expression_) {}

    template<typename Units, tyr::TaskKind Kind>
    void initialize(runir::kr::features::UnitContext<Units, Kind>& context)
    {
        semantics::denote<Kind>(expression,
                                context.second.state(),
                                value.initialize(context.first->scratch()),
                                [&](auto key) { return operand(context, key).result(); });
    }

    /// Never asked: a static unit is not updated.
    template<typename Units, tyr::TaskKind Kind>
    bool update(runir::kr::features::UnitContext<Units, Kind>& /*context*/)
    { throw std::logic_error("Incremental DL: a static constructor is not updated."); }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

#endif
