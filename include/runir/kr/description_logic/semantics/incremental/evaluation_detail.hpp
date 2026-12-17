// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_DETAIL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INCREMENTAL_EVALUATION_DETAIL_HPP_

#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/incremental/declarations.hpp"
#include "runir/kr/description_logic/semantics/incremental/state_delta.hpp"
#include "runir/kr/description_logic/semantics/incremental/delta.hpp"
#include "runir/kr/description_logic/semantics/interning.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"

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
#include <span>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/bits.hpp>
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

/// Retained storage shared by constructor-specific update operations.
/// Set each affected element to its final membership, avoiding transient deltas.
template<ConceptOrRoleTag Category>
class DenotationState
{
    urd::builder<Denotation<Category>, runir::kr::description_logic::semantics::DenotationRepository> m_result;
    features::incremental::Delta<Category> m_delta;
    /// The repository its result is read through (a view of its builder).
    const DenotationRepository* m_denotations = nullptr;

    [[nodiscard]] DenotationBuilderView<Category> result() const noexcept { return urd::resolve(m_result, *m_denotations); }

public:
    /// Initialize storage and return its builder for construction without recording changes.
    /// Its words drawn from `records`, read through `denotations`.
    auto& initialize(ygg::uint_t num_objects, RecordStorage& records, const DenotationRepository& denotations)
    {
        semantics::initialize(m_result, num_objects, records);
        m_denotations = &denotations;
        m_delta.clear();
        return m_result;
    }

    void clear_delta() noexcept { m_delta.clear(); }

    [[nodiscard]] const auto& builder() const noexcept { return m_result; }

    [[nodiscard]] const auto& delta() const noexcept { return m_delta; }

    [[nodiscard]] size_t size() const { return result().values().bits().storage_bits().count(); }

    /// Copy a complete result while retaining storage and clearing previous changes.
    template<typename Source>
        requires DenotationViewConcept<Source, Category>
    auto& assign(Source source, RecordStorage& records, const DenotationRepository& denotations)
    {
        semantics::assign(m_result, source, records);
        m_denotations = &denotations;
        m_delta.clear();
        return m_result;
    }

    [[nodiscard]] bool contains(DenotationElementView<Category> value) const
    {
        if constexpr (std::same_as<Category, ConceptTag>)
            return result().contains(value.index());
        else
            return result().contains(value.first.index(), value.second.index());
    }

    /// Update membership and record its change exactly once.
    void set(DenotationElementView<Category> value, bool present)
    {
        if (contains(value) == present)
            return;
        (present ? m_delta.added : m_delta.removed).push_back(value);
        if constexpr (std::same_as<Category, ConceptTag>)
            m_result.set(value.index(), present);
        else
            m_result.set(value.first.index(), value.second.index(), present);
    }

    /// Internal computations use indices; construct views only for recorded changes.
    void set(urd::index<tyr::formalism::Object> object, bool present, const tyr::formalism::Repository& repository)
        requires std::same_as<Category, ConceptTag>
    {
        if (result().contains(object) != present)
            set(urd::resolve(object, repository), present);
    }

    void set(urd::index<tyr::formalism::Object> source, urd::index<tyr::formalism::Object> target, bool present, const tyr::formalism::Repository& repository)
        requires std::same_as<Category, RoleTag>
    {
        if (result().contains(source, target) != present)
            set(std::pair(urd::resolve(source, repository), urd::resolve(target, repository)), present);
    }

    /// Row computations produce a complete row; dependent evaluators need only changed pairs.
    /// Compare old and new membership before overwriting it, recording the exact delta.
    void update_row(urd::index<tyr::formalism::Object> source, urd::bitset_span<const ygg::uint_t> row, const tyr::formalism::Repository& repository)
        requires std::same_as<Category, RoleTag>
    {
        // Each XOR word is captured before its changed memberships are updated.
        urd::for_each_bit(
            [&](size_t target)
            {
                const auto object = urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(target));
                set(source, object, row.test(static_cast<ygg::uint_t>(target)), repository);
            },
            [](auto before, auto after) { return before ^ after; },
            m_result.get(source),
            row);
    }

    [[nodiscard]] DenotationBuilderView<Category> result(const DenotationRepository& repository) const noexcept { return urd::resolve(m_result, repository); }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// An input: the value of the feature bound to it, brought up to date from that feature's change (the delta's inputs).
template<tyr::TaskKind Kind, CategoryTag Category>
struct InputEvaluator
{
    runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> identifier;
    DenotationState<Category> value;

    explicit InputEvaluator(runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> identifier_) : identifier(identifier_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    { value.assign(semantics::detail::input_denotation<Kind, Category>(identifier, context), graph.records(), graph.denotations()); }

    /// From its feature's change; false where that is not known (the node is then evaluated afresh).
    bool update(EvaluationGraph<Kind>& graph, const StateDelta& delta, runir::kr::relational::Workspace&)
    {
        const auto& change = delta.inputs->change(identifier);
        if (!change)
            return false;
        runir::kr::features::for_each_element_change<Category>(*change,
                                                               graph.repository(),
                                                               [&](const auto& element, bool added)
                                                               {
                                                                   if (value.contains(element) == added)
                                                                       throw std::invalid_argument("Incremental DL: an input's change does not match its value.");
                                                                   value.set(element, added);
                                                               });
        return true;
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category, tyr::formalism::FactKind Fact>
struct AtomicEvaluator
{
    tyr::formalism::PredicateView<Fact> predicate;
    DenotationState<Category> value;

    explicit AtomicEvaluator(tyr::formalism::PredicateView<Fact> predicate_) : predicate(predicate_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    {
        if (!graph.repository().contains(predicate))
            throw std::invalid_argument("Incremental DL: predicate does not belong to the task repository.");
        auto& builder = value.initialize(semantics::detail::num_objects<Kind>(context), graph.records(), graph.denotations());
        for (const auto atom : context.state().atoms(predicate))
        {
            const auto objects = atom.row().template get<urd::index<tyr::formalism::Object>>();
            if constexpr (std::same_as<Category, ConceptTag>)
                builder.set(objects[0], true);
            else
                builder.set(objects[0], objects[1], true);
        }
    }

    bool update(EvaluationGraph<Kind>&, const StateDelta& delta, runir::kr::relational::Workspace&)
    {
        if constexpr (std::same_as<Fact, tyr::formalism::FluentTag>)
            update_atoms(delta.added.fluent_atoms, delta.removed.fluent_atoms);
        else
            update_atoms(delta.added.derived_atoms, delta.removed.derived_atoms);
        return true;
    }

private:
    static DenotationElementView<Category> atom_element(tyr::formalism::AtomView<tyr::GroundTag, Fact> atom)
    {
        const auto objects = atom.row().template resolve<tyr::formalism::Object>();
        if constexpr (std::same_as<Category, ConceptTag>)
            return objects[0];
        else
            return std::pair(objects[0], objects[1]);
    }

    void update_atoms(std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> added,
                      std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> removed)
    {
        const auto present = [&](auto atom) { return value.contains(atom_element(atom)); };
        const auto change = [&](auto atom, bool is_present) { value.set(atom_element(atom), is_present); };
        for (const auto atom : added)
            if (atom.predicate() == predicate && present(atom))
                throw std::invalid_argument("Incremental DL: added atom is already present.");
        for (const auto atom : removed)
            if (atom.predicate() == predicate)
            {
                if (!present(atom))
                    throw std::invalid_argument("Incremental DL: removed atom is absent.");
                change(atom, false);
            }
        for (const auto atom : added)
            if (atom.predicate() == predicate)
                change(atom, true);
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// The rows marked for recomputation, in the order marked.
using MarkedRows = urd::Store<urd::set<urd::index<tyr::formalism::Object>>, urd::dense, urd::insertion_ordered>;

struct ClosureWorkspace
{
    struct Frame
    {
        ygg::uint_t vertex;
        urd::set_bit_indices_view<ygg::uint_t>::Iterator next;
    };

    urd::Store<urd::sequence<size_t>> discovery;
    urd::Store<urd::sequence<size_t>> lowlink;
    urd::Store<urd::set<ygg::uint_t>, urd::dense> active;  ///< The vertices on active_stack.
    urd::Store<urd::sequence<Frame>> frames;
    urd::Store<urd::sequence<ygg::uint_t>> active_stack;
    urd::Store<urd::sequence<ygg::uint_t>> component;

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
    }
};

// Iterative Tarjan SCCs (doi:10.1137/0201010), with component-wise closure reuse
// in the style of Purdom (doi:10.1007/BF01940892). Clean rows must already be final;
// dirty successor SCCs finish first. emit must immediately write each row to result
// so later components can reuse it.
template<BaseRoleConstructorTag Tag, std::invocable<urd::index<tyr::formalism::Object>, urd::bitset_span<const ygg::uint_t>> Emit>
void evaluate_closure(Tag,
                      DenotationBuilderView<RoleTag> result,
                      DenotationBuilderView<RoleTag> role,
                      const MarkedRows& dirty,
                      urd::builder<Denotation<ConceptTag>, runir::kr::description_logic::semantics::DenotationRepository>& row,
                      ClosureWorkspace& scratch,
                      Emit emit)
{
    static_assert(std::same_as<Tag, TransitiveClosureTag> || std::same_as<Tag, ReflexiveTransitiveClosureTag>);
    assert(scratch.discovery.size() == role.num_objects());
    const auto is_dirty = [&](ygg::uint_t vertex) { return dirty.contains(urd::index<tyr::formalism::Object>(vertex)); };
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
        scratch.frames.push_back({ vertex, urd::set_bit_indices(role.value(urd::index<tyr::formalism::Object>(vertex))).begin() });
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
            if (frame.next != std::default_sentinel)
            {
                const auto target = static_cast<ygg::uint_t>(*frame.next);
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

            auto reached = row.get();
            reached.reset();
            if (std::same_as<Tag, ReflexiveTransitiveClosureTag> || scratch.component.size() > 1)
                for (const auto member : scratch.component)
                    reached.set(member);
            for (const auto member : scratch.component)
                for (const auto neighbor : urd::set_bit_indices(role.value(urd::index<tyr::formalism::Object>(member))))
                {
                    const auto target = static_cast<ygg::uint_t>(neighbor);
                    if (!reached.test(target))
                    {
                        reached.set(target);
                        // A strict singleton self-edge must not reuse its unfinished row.
                        if (target != member)
                        {
                            assert(!is_dirty(target) || (scratch.discovery[target] && !scratch.active.contains(target)));
                            reached |= result.value(urd::index<tyr::formalism::Object>(target));
                        }
                    }
                }
            for (const auto member : scratch.component)
                emit(urd::index<tyr::formalism::Object>(member), urd::bitset_span<const ygg::uint_t>(reached));
        }
    }
}

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// Scratch shared by sequential constructor updates; no denotation owns it. Its denotations' words, and those of the
/// results it initializes, are drawn from `records` and read through `denotations` (the graph's).
struct SetOperationWorkspace
{
    RecordStorage* records = nullptr;
    const DenotationRepository* denotations = nullptr;
    MarkedRows rows { urd::layer { 0 } };
    ygg::uint_t num_objects = 0;
    urd::builder<Denotation<ConceptTag>, runir::kr::description_logic::semantics::DenotationRepository> row;
    ClosureWorkspace closure;

    void initialize(ygg::uint_t num_objects_, RecordStorage& records_, const DenotationRepository& denotations_)
    {
        records = &records_;
        denotations = &denotations_;
        num_objects = num_objects_;
        rows.clear();
        rows.reserve(num_objects);
        semantics::initialize(row, num_objects, records_);
        closure.initialize(num_objects);
    }

    void mark(urd::index<tyr::formalism::Object> source) { rows.insert(source); }

    [[nodiscard]] bool is_marked(urd::index<tyr::formalism::Object> source) const { return rows.contains(source); }

    void clear_rows() noexcept { rows.clear(); }

    void mark_all()
    {
        clear_rows();
        for (ygg::uint_t source = 0; source < num_objects; ++source)
            mark(urd::index<tyr::formalism::Object>(source));
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

template<ConceptOrRoleTag Category, std::invocable<DenotationElementView<Category>> Function>
void for_changed(const features::incremental::Delta<Category>& delta, Function function)
{
    for (const auto& value : delta.added)
        function(value);
    for (const auto& value : delta.removed)
        function(value);
}

template<ConceptOrRoleTag Category>
bool contains(DenotationBuilderView<Category> input, DenotationElementView<Category> value)
{
    if constexpr (std::same_as<Category, ConceptTag>)
        return input.value().test(static_cast<ygg::uint_t>(value.index().value));
    else
        return input.value(value.first.index()).test(static_cast<ygg::uint_t>(value.second.index().value));
}

inline void mark_sources(SetOperationWorkspace& workspace, const features::incremental::Delta<RoleTag>& delta)
{
    for_changed(delta, [&](auto edge) { workspace.mark(edge.first.index()); });
}

inline void mark_predecessors(SetOperationWorkspace& workspace, DenotationBuilderView<RoleTag> role, urd::index<tyr::formalism::Object> target)
{
    const auto index = static_cast<ygg::uint_t>(target.value);
    for (ygg::uint_t source = 0; source < role.num_objects(); ++source)
        if (!workspace.is_marked(urd::index<tyr::formalism::Object>(source)) && role.value(urd::index<tyr::formalism::Object>(source)).test(index))
            workspace.mark(urd::index<tyr::formalism::Object>(source));
}

template<ConceptOrRoleTag Category>
void mark_predecessors(SetOperationWorkspace& workspace, DenotationBuilderView<RoleTag> role, const features::incremental::Delta<Category>& delta)
{
    if (delta.empty())
        return;

    // Row evaluation starts after discovery, so its scratch can first deduplicate changed targets.
    auto targets = workspace.row.get();
    targets.reset();
    for_changed(delta,
                [&](auto value)
                {
                    if constexpr (std::same_as<Category, ConceptTag>)
                        targets.set(static_cast<ygg::uint_t>(value.index().value));
                    else
                        targets.set(static_cast<ygg::uint_t>(value.first.index().value));
                });
    const auto indices = urd::set_bit_indices(targets);
    auto it = indices.begin();
    const auto first = *it;
    if (++it == indices.end())
    {
        mark_predecessors(workspace, role, urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(first)));
        return;
    }
    for (ygg::uint_t source = 0; source < role.num_objects(); ++source)
        if (!workspace.is_marked(urd::index<tyr::formalism::Object>(source)) && role.value(urd::index<tyr::formalism::Object>(source)).intersects(targets))
            workspace.mark(urd::index<tyr::formalism::Object>(source));
}

template<BaseConceptConstructorTag Tag>
bool number_restriction(size_t count, ygg::uint_t threshold)
{
    if constexpr (std::same_as<Tag, AtLeastNumberRestrictionTag> || std::same_as<Tag, QualifiedAtLeastNumberRestrictionTag>)
        return count >= threshold;
    else if constexpr (std::same_as<Tag, AtMostNumberRestrictionTag> || std::same_as<Tag, QualifiedAtMostNumberRestrictionTag>)
        return count <= threshold;
    else
    {
        static_assert(std::same_as<Tag, ExactNumberRestrictionTag> || std::same_as<Tag, QualifiedExactNumberRestrictionTag>);
        return count == threshold;
    }
}

template<std::invocable<urd::index<tyr::formalism::Object>, urd::bitset_span<const ygg::uint_t>> Emit>
void evaluate_rows(RestrictionTag, DenotationBuilderView<RoleTag> role, DenotationBuilderView<ConceptTag> concept_, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
    {
        auto row = workspace.row.get();
        row.copy_from(role.value(source));
        row &= concept_.value();
        emit(source, urd::bitset_span<const ygg::uint_t>(row));
    }
}

template<BaseConceptConstructorTag Tag, std::invocable<urd::index<tyr::formalism::Object>, bool> Emit>
void evaluate_rows(Tag, DenotationBuilderView<RoleTag> role, DenotationBuilderView<ConceptTag> concept_, SetOperationWorkspace& workspace, Emit emit)
{
    static_assert(std::same_as<Tag, ValueRestrictionTag> || std::same_as<Tag, ExistentialQuantificationTag>);
    for (const auto source : workspace.rows)
    {
        const auto present =
            std::same_as<Tag, ValueRestrictionTag> ? role.value(source).is_subset_of(concept_.value()) : role.value(source).intersects(concept_.value());
        emit(source, present);
    }
}

template<BaseConceptConstructorTag Tag, std::invocable<urd::index<tyr::formalism::Object>, bool> Emit>
void evaluate_rows(Tag, DenotationBuilderView<RoleTag> role, ygg::uint_t threshold, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
        emit(source, number_restriction<Tag>(role.value(source).count(), threshold));
}

template<BaseConceptConstructorTag Tag, std::invocable<urd::index<tyr::formalism::Object>, bool> Emit>
void evaluate_rows(Tag,
                   DenotationBuilderView<RoleTag> role,
                   DenotationBuilderView<ConceptTag> concept_,
                   ygg::uint_t threshold,
                   SetOperationWorkspace& workspace,
                   Emit emit)
{
    for (const auto source : workspace.rows)
    {
        const auto count = role.value(source).count_intersection(concept_.value());
        emit(source, number_restriction<Tag>(count, threshold));
    }
}

template<BaseConceptConstructorTag Tag, std::invocable<urd::index<tyr::formalism::Object>, bool> Emit>
void evaluate_rows(Tag, DenotationBuilderView<RoleTag> lhs, DenotationBuilderView<RoleTag> rhs, SetOperationWorkspace& workspace, Emit emit)
{
    static_assert(std::same_as<Tag, RoleValueMapTag> || std::same_as<Tag, AgreementTag>);
    for (const auto source : workspace.rows)
    {
        const auto present = std::same_as<Tag, RoleValueMapTag> ? lhs.value(source).is_subset_of(rhs.value(source)) : lhs.value(source) == rhs.value(source);
        emit(source, present);
    }
}

template<typename Objects, typename Emit>
    requires std::ranges::forward_range<const Objects> && std::ranges::sized_range<const Objects>
             && std::same_as<std::ranges::range_value_t<const Objects>, tyr::formalism::ObjectView>
             && std::convertible_to<std::ranges::range_reference_t<const Objects>, const tyr::formalism::ObjectView&>
             && std::invocable<Emit, urd::index<tyr::formalism::Object>, bool>
void evaluate_rows(RoleFillersTag, DenotationBuilderView<RoleTag> role, const Objects& fillers, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
    {
        bool present = true;
        for (const auto filler : fillers)
            if (!role.value(source).test(static_cast<ygg::uint_t>(filler.index().value)))
            {
                present = false;
                break;
            }
        emit(source, present);
    }
}

template<std::invocable<urd::index<tyr::formalism::Object>, urd::bitset_span<const ygg::uint_t>> Emit>
void evaluate_rows(CompositionTag, DenotationBuilderView<RoleTag> lhs, DenotationBuilderView<RoleTag> rhs, SetOperationWorkspace& workspace, Emit emit)
{
    for (const auto source : workspace.rows)
    {
        auto row = workspace.row.get();
        row.reset();
        for (const auto middle : urd::set_bit_indices(lhs.value(source)))
            row |= rhs.value(urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(middle)));
        emit(source, urd::bitset_span<const ygg::uint_t>(row));
    }
}

template<BaseRoleConstructorTag Tag, std::invocable<urd::index<tyr::formalism::Object>, urd::bitset_span<const ygg::uint_t>> Emit>
void evaluate_rows(Tag,
                   const urd::builder<Denotation<RoleTag>, runir::kr::description_logic::semantics::DenotationRepository>& result,
                   DenotationBuilderView<RoleTag> role,
                   SetOperationWorkspace& workspace,
                   Emit emit)
{ evaluate_closure(Tag {}, urd::resolve(result, *workspace.denotations), role, workspace.rows, workspace.row, workspace.closure, emit); }

template<ConceptOrRoleTag Category>
void initialize_set(IntersectionTag,
                    DenotationState<Category>& output,
                    DenotationBuilderView<Category> lhs,
                    const features::incremental::Delta<Category>&,
                    DenotationBuilderView<Category> rhs,
                    const features::incremental::Delta<Category>&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(lhs.num_objects(), *workspace.records, *workspace.denotations);
    auto bits = result.storage_bits();
    bits.copy_from(lhs.values().bits().storage_bits());
    bits &= rhs.values().bits().storage_bits();
}

template<ConceptOrRoleTag Category>
void update_set(IntersectionTag,
                DenotationState<Category>& output,
                DenotationBuilderView<Category> lhs,
                const features::incremental::Delta<Category>& lhs_delta,
                DenotationBuilderView<Category> rhs,
                const features::incremental::Delta<Category>& rhs_delta,
                SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    const auto update = [&](DenotationElementView<Category> value) { output.set(value, contains(lhs, value) && contains(rhs, value)); };
    for_changed(lhs_delta, update);
    for_changed(rhs_delta, update);
}

template<ConceptOrRoleTag Category>
void initialize_set(UnionTag,
                    DenotationState<Category>& output,
                    DenotationBuilderView<Category> lhs,
                    const features::incremental::Delta<Category>&,
                    DenotationBuilderView<Category> rhs,
                    const features::incremental::Delta<Category>&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(lhs.num_objects(), *workspace.records, *workspace.denotations);
    auto bits = result.storage_bits();
    bits.copy_from(lhs.values().bits().storage_bits());
    bits |= rhs.values().bits().storage_bits();
}

template<ConceptOrRoleTag Category>
void update_set(UnionTag,
                DenotationState<Category>& output,
                DenotationBuilderView<Category> lhs,
                const features::incremental::Delta<Category>& lhs_delta,
                DenotationBuilderView<Category> rhs,
                const features::incremental::Delta<Category>& rhs_delta,
                SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    const auto update = [&](DenotationElementView<Category> value) { output.set(value, contains(lhs, value) || contains(rhs, value)); };
    for_changed(lhs_delta, update);
    for_changed(rhs_delta, update);
}

inline void initialize_set(NegationTag,
                           DenotationState<ConceptTag>& output,
                           DenotationBuilderView<ConceptTag> input,
                           const features::incremental::Delta<ConceptTag>&,
                           SetOperationWorkspace& workspace)
{ output.assign(input, *workspace.records, *workspace.denotations).flip(); }

inline void update_set(NegationTag,
                       DenotationState<ConceptTag>& output,
                       DenotationBuilderView<ConceptTag> input,
                       const features::incremental::Delta<ConceptTag>& delta,
                       SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    for_changed(delta, [&](auto value) { output.set(value, !contains(input, value)); });
}

inline void initialize_set(ComplementTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<RoleTag> input,
                           const features::incremental::Delta<RoleTag>&,
                           SetOperationWorkspace& workspace)
{ output.assign(input, *workspace.records, *workspace.denotations).flip(); }

inline void update_set(ComplementTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<RoleTag> input,
                       const features::incremental::Delta<RoleTag>& delta,
                       SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    for_changed(delta, [&](auto value) { output.set(value, !contains(input, value)); });
}

inline void initialize_set(InverseTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<RoleTag> input,
                           const features::incremental::Delta<RoleTag>&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(input.num_objects(), *workspace.records, *workspace.denotations);
    for (const auto [source, target] : input.indices())
        result.set(target, source, true);
}

inline void update_set(InverseTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<RoleTag> input,
                       const features::incremental::Delta<RoleTag>& delta,
                       SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    for_changed(delta, [&](auto edge) { output.set({ edge.second, edge.first }, contains(input, edge)); });
}

inline void initialize_set(IdentityTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<ConceptTag> input,
                           const features::incremental::Delta<ConceptTag>&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(input.num_objects(), *workspace.records, *workspace.denotations);
    for (const auto object : input.indices())
        result.set(object, object, true);
}

inline void update_set(IdentityTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<ConceptTag> input,
                       const features::incremental::Delta<ConceptTag>& delta,
                       SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    for_changed(delta, [&](auto object) { output.set({ object, object }, contains(input, object)); });
}

inline void initialize_set(RestrictionTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<RoleTag> role,
                           const features::incremental::Delta<RoleTag>&,
                           DenotationBuilderView<ConceptTag> concept_,
                           const features::incremental::Delta<ConceptTag>&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(role.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(RestrictionTag {}, role, concept_, workspace, [&](auto source, auto row) { semantics::assign_row(result, source, row); });
}

inline void update_set(RestrictionTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<RoleTag> role,
                       const features::incremental::Delta<RoleTag>& role_delta,
                       DenotationBuilderView<ConceptTag> concept_,
                       const features::incremental::Delta<ConceptTag>& concept_delta,
                       SetOperationWorkspace& workspace)
{
    output.clear_delta();
    workspace.clear_rows();
    mark_sources(workspace, role_delta);
    mark_predecessors(workspace, role, concept_delta);
    evaluate_rows(RestrictionTag {},
                  role,
                  concept_,
                  workspace,
                  [&](auto source, auto row) { output.update_row(source, row, role.context().template get<tyr::formalism::Repository>()); });
}

template<BaseConceptConstructorTag Tag>
void initialize_set(Tag,
                    DenotationState<ConceptTag>& output,
                    DenotationBuilderView<RoleTag> role,
                    const features::incremental::Delta<RoleTag>&,
                    DenotationBuilderView<ConceptTag> concept_,
                    const features::incremental::Delta<ConceptTag>&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(role.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(Tag {}, role, concept_, workspace, [&](auto source, bool present) { result.set(source, present); });
}

template<BaseConceptConstructorTag Tag>
void update_set(Tag,
                DenotationState<ConceptTag>& output,
                DenotationBuilderView<RoleTag> role,
                const features::incremental::Delta<RoleTag>& role_delta,
                DenotationBuilderView<ConceptTag> concept_,
                const features::incremental::Delta<ConceptTag>& concept_delta,
                SetOperationWorkspace& workspace)
{
    output.clear_delta();
    workspace.clear_rows();
    mark_sources(workspace, role_delta);
    mark_predecessors(workspace, role, concept_delta);
    evaluate_rows(Tag {},
                  role,
                  concept_,
                  workspace,
                  [&](auto source, bool present) { output.set(source, present, role.context().template get<tyr::formalism::Repository>()); });
}

template<BaseConceptConstructorTag Tag>
void initialize_set(Tag,
                    DenotationState<ConceptTag>& output,
                    DenotationBuilderView<RoleTag> role,
                    const features::incremental::Delta<RoleTag>&,
                    ygg::uint_t threshold,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(role.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(Tag {}, role, threshold, workspace, [&](auto source, bool present) { result.set(source, present); });
}

template<BaseConceptConstructorTag Tag>
void update_set(Tag,
                DenotationState<ConceptTag>& output,
                DenotationBuilderView<RoleTag> role,
                const features::incremental::Delta<RoleTag>& delta,
                ygg::uint_t threshold,
                SetOperationWorkspace& workspace)
{
    output.clear_delta();
    workspace.clear_rows();
    mark_sources(workspace, delta);
    evaluate_rows(Tag {},
                  role,
                  threshold,
                  workspace,
                  [&](auto source, bool present) { output.set(source, present, role.context().template get<tyr::formalism::Repository>()); });
}

template<BaseConceptConstructorTag Tag>
void initialize_set(Tag,
                    DenotationState<ConceptTag>& output,
                    DenotationBuilderView<RoleTag> role,
                    const features::incremental::Delta<RoleTag>&,
                    DenotationBuilderView<ConceptTag> concept_,
                    const features::incremental::Delta<ConceptTag>&,
                    ygg::uint_t threshold,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(role.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(Tag {}, role, concept_, threshold, workspace, [&](auto source, bool present) { result.set(source, present); });
}

template<BaseConceptConstructorTag Tag>
void update_set(Tag,
                DenotationState<ConceptTag>& output,
                DenotationBuilderView<RoleTag> role,
                const features::incremental::Delta<RoleTag>& role_delta,
                DenotationBuilderView<ConceptTag> concept_,
                const features::incremental::Delta<ConceptTag>& concept_delta,
                ygg::uint_t threshold,
                SetOperationWorkspace& workspace)
{
    output.clear_delta();
    workspace.clear_rows();
    mark_sources(workspace, role_delta);
    mark_predecessors(workspace, role, concept_delta);
    evaluate_rows(Tag {},
                  role,
                  concept_,
                  threshold,
                  workspace,
                  [&](auto source, bool present) { output.set(source, present, role.context().template get<tyr::formalism::Repository>()); });
}

template<BaseConceptConstructorTag Tag>
void initialize_set(Tag,
                    DenotationState<ConceptTag>& output,
                    DenotationBuilderView<RoleTag> lhs,
                    const features::incremental::Delta<RoleTag>&,
                    DenotationBuilderView<RoleTag> rhs,
                    const features::incremental::Delta<RoleTag>&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(lhs.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(Tag {}, lhs, rhs, workspace, [&](auto source, bool present) { result.set(source, present); });
}

template<BaseConceptConstructorTag Tag>
void update_set(Tag,
                DenotationState<ConceptTag>& output,
                DenotationBuilderView<RoleTag> lhs,
                const features::incremental::Delta<RoleTag>& lhs_delta,
                DenotationBuilderView<RoleTag> rhs,
                const features::incremental::Delta<RoleTag>& rhs_delta,
                SetOperationWorkspace& workspace)
{
    output.clear_delta();
    workspace.clear_rows();
    mark_sources(workspace, lhs_delta);
    mark_sources(workspace, rhs_delta);
    evaluate_rows(Tag {},
                  lhs,
                  rhs,
                  workspace,
                  [&](auto source, bool present) { output.set(source, present, lhs.context().template get<tyr::formalism::Repository>()); });
}

template<typename Objects>
    requires std::ranges::forward_range<const Objects> && std::ranges::sized_range<const Objects>
             && std::same_as<std::ranges::range_value_t<const Objects>, tyr::formalism::ObjectView>
             && std::convertible_to<std::ranges::range_reference_t<const Objects>, const tyr::formalism::ObjectView&>
void initialize_set(RoleFillersTag,
                    DenotationState<ConceptTag>& output,
                    DenotationBuilderView<RoleTag> role,
                    const features::incremental::Delta<RoleTag>&,
                    const Objects& fillers,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(role.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(RoleFillersTag {}, role, fillers, workspace, [&](auto source, bool present) { result.set(source, present); });
}

template<typename Objects>
    requires std::ranges::forward_range<const Objects> && std::ranges::sized_range<const Objects>
             && std::same_as<std::ranges::range_value_t<const Objects>, tyr::formalism::ObjectView>
             && std::convertible_to<std::ranges::range_reference_t<const Objects>, const tyr::formalism::ObjectView&>
void update_set(RoleFillersTag,
                DenotationState<ConceptTag>& output,
                DenotationBuilderView<RoleTag> role,
                const features::incremental::Delta<RoleTag>& delta,
                const Objects& fillers,
                SetOperationWorkspace& workspace)
{
    output.clear_delta();
    workspace.clear_rows();
    mark_sources(workspace, delta);
    evaluate_rows(RoleFillersTag {},
                  role,
                  fillers,
                  workspace,
                  [&](auto source, bool present) { output.set(source, present, role.context().template get<tyr::formalism::Repository>()); });
}

inline void initialize_set(CompositionTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<RoleTag> lhs,
                           const features::incremental::Delta<RoleTag>&,
                           DenotationBuilderView<RoleTag> rhs,
                           const features::incremental::Delta<RoleTag>&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(lhs.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(CompositionTag {}, lhs, rhs, workspace, [&](auto source, auto row) { semantics::assign_row(result, source, row); });
}

inline void update_set(CompositionTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<RoleTag> lhs,
                       const features::incremental::Delta<RoleTag>& lhs_delta,
                       DenotationBuilderView<RoleTag> rhs,
                       const features::incremental::Delta<RoleTag>& rhs_delta,
                       SetOperationWorkspace& workspace)
{
    output.clear_delta();
    workspace.clear_rows();
    mark_sources(workspace, lhs_delta);
    mark_predecessors(workspace, lhs, rhs_delta);
    // ponytail: affected rows are rebuilt; retain witness counts if dense rows dominate profiling.
    evaluate_rows(CompositionTag {},
                  lhs,
                  rhs,
                  workspace,
                  [&](auto source, auto row) { output.update_row(source, row, lhs.context().template get<tyr::formalism::Repository>()); });
}

template<BaseRoleConstructorTag Tag>
void initialize_set(Tag,
                    DenotationState<RoleTag>& output,
                    DenotationBuilderView<RoleTag> role,
                    const features::incremental::Delta<RoleTag>&,
                    SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(role.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(Tag {}, result, role, workspace, [&](auto source, auto row) { semantics::assign_row(result, source, row); });
}

template<BaseRoleConstructorTag Tag>
void update_set(Tag,
                DenotationState<RoleTag>& output,
                DenotationBuilderView<RoleTag> role,
                const features::incremental::Delta<RoleTag>& delta,
                SetOperationWorkspace& workspace)
{
    output.clear_delta();
    workspace.clear_rows();
    // Read all dirty predecessors from the old closure before modifying it.
    mark_sources(workspace, delta);
    mark_predecessors(workspace, output.result(*workspace.denotations), delta);
    evaluate_rows(Tag {},
                  output.builder(),
                  role,
                  workspace,
                  [&](auto source, auto row) { output.update_row(source, row, role.context().template get<tyr::formalism::Repository>()); });
}

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

template<tyr::TaskKind Kind>
struct FillersEvaluator
{
    EvaluationIndex<RoleTag> role;
    ConceptView<RoleFillersTag> expression;
    DenotationState<ConceptTag> value;

    FillersEvaluator(EvaluationIndex<RoleTag> role_, ConceptView<RoleFillersTag> expression_) : role(role_), expression(expression_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { initialize_set(RoleFillersTag {}, value, graph.result(role), graph.change(role), expression.objects(), graph.set_workspace()); }

    bool update(EvaluationGraph<Kind>& graph, const StateDelta&, runir::kr::relational::Workspace&)
    {
        update_set(RoleFillersTag {}, value, graph.result(role), graph.change(role), expression.objects(), graph.set_workspace());
        return true;
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

template<tyr::TaskKind Kind, typename Tag>
struct NumberRestrictionEvaluator
{
    EvaluationIndex<RoleTag> role;
    ygg::uint_t threshold;
    DenotationState<ConceptTag> value;

    NumberRestrictionEvaluator(EvaluationIndex<RoleTag> role_, ygg::uint_t threshold_) : role(role_), threshold(threshold_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { initialize_set(Tag {}, value, graph.result(role), graph.change(role), threshold, graph.set_workspace()); }

    bool update(EvaluationGraph<Kind>& graph, const StateDelta&, runir::kr::relational::Workspace&)
    {
        update_set(Tag {}, value, graph.result(role), graph.change(role), threshold, graph.set_workspace());
        return true;
    }
};

template<tyr::TaskKind Kind, typename Tag>
struct QualifiedNumberRestrictionEvaluator
{
    EvaluationIndex<RoleTag> role;
    EvaluationIndex<ConceptTag> qualifier;
    ygg::uint_t threshold;
    DenotationState<ConceptTag> value;

    QualifiedNumberRestrictionEvaluator(EvaluationIndex<RoleTag> role_, EvaluationIndex<ConceptTag> qualifier_, ygg::uint_t threshold_) :
        role(role_),
        qualifier(qualifier_),
        threshold(threshold_)
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        initialize_set(Tag {},
                       value,
                       graph.result(role),
                       graph.change(role),
                       graph.result(qualifier),
                       graph.change(qualifier),
                       threshold,
                       graph.set_workspace());
    }

    bool update(EvaluationGraph<Kind>& graph, const StateDelta&, runir::kr::relational::Workspace&)
    {
        update_set(Tag {}, value, graph.result(role), graph.change(role), graph.result(qualifier), graph.change(qualifier), threshold, graph.set_workspace());
        return true;
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category, typename Tag, ConceptOrRoleTag Input>
struct UnarySetEvaluator
{
    EvaluationIndex<Input> child;
    DenotationState<Category> value;

    explicit UnarySetEvaluator(EvaluationIndex<Input> child_) : child(child_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { initialize_set(Tag {}, value, graph.result(child), graph.change(child), graph.set_workspace()); }

    bool update(EvaluationGraph<Kind>& graph, const StateDelta&, runir::kr::relational::Workspace&)
    {
        update_set(Tag {}, value, graph.result(child), graph.change(child), graph.set_workspace());
        return true;
    }
};

template<tyr::TaskKind Kind, CategoryTag Category, typename Tag, ConceptOrRoleTag Left, ConceptOrRoleTag Right>
struct BinarySetEvaluator
{
    EvaluationIndex<Left> lhs;
    EvaluationIndex<Right> rhs;
    DenotationState<Category> value;

    BinarySetEvaluator(EvaluationIndex<Left> lhs_, EvaluationIndex<Right> rhs_) : lhs(lhs_), rhs(rhs_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { initialize_set(Tag {}, value, graph.result(lhs), graph.change(lhs), graph.result(rhs), graph.change(rhs), graph.set_workspace()); }

    bool update(EvaluationGraph<Kind>& graph, const StateDelta&, runir::kr::relational::Workspace&)
    {
        update_set(Tag {}, value, graph.result(lhs), graph.change(lhs), graph.result(rhs), graph.change(rhs), graph.set_workspace());
        return true;
    }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category>
struct StaticEvaluator
{
    ConstructorView<Category> expression;
    DenotationState<Category> value;
    bool initialized = false;

    explicit StaticEvaluator(ConstructorView<Category> expression_) : expression(expression_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    {
        if (!initialized)
        {
            value.assign(semantics::evaluate<Kind>(expression, context), graph.records(), graph.denotations());
            initialized = true;
        }
    }

    bool update(EvaluationGraph<Kind>&, const StateDelta&, runir::kr::relational::Workspace&) { return true; }
};

}  // namespace runir::kr::description_logic::semantics::incremental::detail

namespace runir::kr::description_logic::semantics::incremental::detail
{

/// A prepared constructor owns its output and its typed dependencies. The graph
/// visits this evaluator directly; expression dispatch happens only at preparation.
template<tyr::TaskKind Kind, CategoryTag Category>
class FeatureNode
{
public:
    FeatureNode(ConstructorView<Category> expression, GraphBuilder<Kind>& graph);

    [[nodiscard]] ConstructorView<Category> get_expression() const noexcept { return m_expression; }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context);
    /// Whether it could be brought up to date from the delta (else it is initialized).
    bool update(EvaluationGraph<Kind>& graph, const StateDelta& delta, runir::kr::relational::Workspace& workspace);

    [[nodiscard]] std::span<const ygg::uint_t> get_dependencies() const noexcept { return m_dependencies; }

    [[nodiscard]] DenotationBuilderView<Category> result(const DenotationRepository& repository) const { return state().result(repository); }

    [[nodiscard]] const auto& delta() const { return state().delta(); }

    [[nodiscard]] size_t size() const { return state().size(); }

private:
    using ConceptOperations = boost::mp11::mp_list<AtomicEvaluator<Kind, Category, tyr::formalism::FluentTag>,
                                                   AtomicEvaluator<Kind, Category, tyr::formalism::DerivedTag>,
                                                   UnarySetEvaluator<Kind, Category, NegationTag, ConceptTag>,
                                                   BinarySetEvaluator<Kind, Category, IntersectionTag, ConceptTag, ConceptTag>,
                                                   BinarySetEvaluator<Kind, Category, UnionTag, ConceptTag, ConceptTag>,
                                                   BinarySetEvaluator<Kind, Category, ValueRestrictionTag, RoleTag, ConceptTag>,
                                                   BinarySetEvaluator<Kind, Category, ExistentialQuantificationTag, RoleTag, ConceptTag>,
                                                   BinarySetEvaluator<Kind, Category, RoleValueMapTag, RoleTag, RoleTag>,
                                                   BinarySetEvaluator<Kind, Category, AgreementTag, RoleTag, RoleTag>,
                                                   NumberRestrictionEvaluator<Kind, AtLeastNumberRestrictionTag>,
                                                   NumberRestrictionEvaluator<Kind, AtMostNumberRestrictionTag>,
                                                   NumberRestrictionEvaluator<Kind, ExactNumberRestrictionTag>,
                                                   QualifiedNumberRestrictionEvaluator<Kind, QualifiedAtLeastNumberRestrictionTag>,
                                                   QualifiedNumberRestrictionEvaluator<Kind, QualifiedAtMostNumberRestrictionTag>,
                                                   QualifiedNumberRestrictionEvaluator<Kind, QualifiedExactNumberRestrictionTag>,
                                                   FillersEvaluator<Kind>>;
    using RoleOperations = boost::mp11::mp_list<AtomicEvaluator<Kind, Category, tyr::formalism::FluentTag>,
                                                AtomicEvaluator<Kind, Category, tyr::formalism::DerivedTag>,
                                                UnarySetEvaluator<Kind, Category, ComplementTag, RoleTag>,
                                                UnarySetEvaluator<Kind, Category, InverseTag, RoleTag>,
                                                UnarySetEvaluator<Kind, Category, IdentityTag, ConceptTag>,
                                                UnarySetEvaluator<Kind, Category, TransitiveClosureTag, RoleTag>,
                                                UnarySetEvaluator<Kind, Category, ReflexiveTransitiveClosureTag, RoleTag>,
                                                BinarySetEvaluator<Kind, Category, IntersectionTag, RoleTag, RoleTag>,
                                                BinarySetEvaluator<Kind, Category, UnionTag, RoleTag, RoleTag>,
                                                BinarySetEvaluator<Kind, Category, RestrictionTag, RoleTag, ConceptTag>,
                                                BinarySetEvaluator<Kind, Category, CompositionTag, RoleTag, RoleTag>>;
    using Operations = std::conditional_t<std::same_as<Category, ConceptTag>, ConceptOperations, RoleOperations>;
    using Evaluators = boost::mp11::
        mp_apply<std::variant, boost::mp11::mp_append<boost::mp11::mp_list<StaticEvaluator<Kind, Category>>, Operations, boost::mp11::mp_list<InputEvaluator<Kind, Category>>>>;

    ConstructorView<Category> m_expression;
    urd::Store<urd::sequence<ygg::uint_t>> m_dependencies;
    Evaluators m_evaluator;

    template<template<typename, typename> typename Expression, typename Tag, typename C>
    Evaluators prepare(urd::index_view<Expression<SemanticFamily, Tag>, C> expression, GraphBuilder<Kind>& graph)
    {
        if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::FluentTag>>)
            return AtomicEvaluator<Kind, Category, tyr::formalism::FluentTag>(expression.predicate());
        else if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::DerivedTag>>)
            return AtomicEvaluator<Kind, Category, tyr::formalism::DerivedTag>(expression.predicate());
        else if constexpr (std::same_as<Tag, InputTag>)
            return InputEvaluator<Kind, Category>(expression.input().identifier());
        else if constexpr (std::same_as<Tag, QualifiedAtLeastNumberRestrictionTag> || std::same_as<Tag, QualifiedAtMostNumberRestrictionTag>
                           || std::same_as<Tag, QualifiedExactNumberRestrictionTag>)
            return QualifiedNumberRestrictionEvaluator<Kind, Tag>(graph.prepare(expression.role(), m_dependencies),
                                                                  graph.prepare(expression.qualifier(), m_dependencies),
                                                                  expression.n());
        else if constexpr (std::same_as<Tag, AtLeastNumberRestrictionTag> || std::same_as<Tag, AtMostNumberRestrictionTag>
                           || std::same_as<Tag, ExactNumberRestrictionTag>)
            return NumberRestrictionEvaluator<Kind, Tag>(graph.prepare(expression.role(), m_dependencies), expression.n());
        else if constexpr (std::same_as<Tag, RoleFillersTag>)
            return FillersEvaluator<Kind>(graph.prepare(expression.role(), m_dependencies), expression);
        else if constexpr (std::same_as<Tag, IntersectionTag> || std::same_as<Tag, UnionTag>)
            return BinarySetEvaluator<Kind, Category, Tag, Category, Category>(graph.prepare(expression.left_operand(), m_dependencies),
                                                                               graph.prepare(expression.right_operand(), m_dependencies));
        else if constexpr (std::same_as<Tag, NegationTag> || std::same_as<Tag, ComplementTag> || std::same_as<Tag, InverseTag>
                           || std::same_as<Tag, TransitiveClosureTag> || std::same_as<Tag, ReflexiveTransitiveClosureTag>)
            return UnarySetEvaluator<Kind, Category, Tag, Category>(graph.prepare(expression.operand(), m_dependencies));
        else if constexpr (std::same_as<Tag, IdentityTag>)
            return UnarySetEvaluator<Kind, Category, Tag, ConceptTag>(graph.prepare(expression.operand(), m_dependencies));
        else if constexpr (std::same_as<Tag, RestrictionTag> || std::same_as<Tag, ValueRestrictionTag> || std::same_as<Tag, ExistentialQuantificationTag>)
            return BinarySetEvaluator<Kind, Category, Tag, RoleTag, ConceptTag>(graph.prepare(expression.role(), m_dependencies),
                                                                                graph.prepare(expression.qualifier(), m_dependencies));
        else if constexpr (std::same_as<Tag, CompositionTag> || std::same_as<Tag, RoleValueMapTag> || std::same_as<Tag, AgreementTag>)
            return BinarySetEvaluator<Kind, Category, Tag, RoleTag, RoleTag>(graph.prepare(expression.left_operand(), m_dependencies),
                                                                             graph.prepare(expression.right_operand(), m_dependencies));
        else
            throw std::logic_error("Incremental evaluation: static constructor reached dynamic preparation.");
    }

    [[nodiscard]] const DenotationState<Category>& state() const
    {
        return std::visit([](const auto& evaluator) -> const DenotationState<Category>& { return evaluator.value; }, m_evaluator);
    }
};

template<tyr::TaskKind Kind, CategoryTag Category>
FeatureNode<Kind, Category>::FeatureNode(ConstructorView<Category> expression, GraphBuilder<Kind>& graph) :
    m_expression(expression),
    m_evaluator(expression.is_static() ? Evaluators(StaticEvaluator<Kind, Category>(expression)) :
                                         std::visit([&](auto concrete) { return prepare(concrete, graph); }, expression.variant()))
{
}

template<tyr::TaskKind Kind, CategoryTag Category>
template<StateEvaluationContextConcept<Kind> Context>
void FeatureNode<Kind, Category>::initialize(EvaluationGraph<Kind>& graph, Context& context)
{
    std::visit(
        [&](auto& evaluator)
        {
            evaluator.initialize(graph, context);
            evaluator.value.clear_delta();
        },
        m_evaluator);
}

template<tyr::TaskKind Kind, CategoryTag Category>
bool FeatureNode<Kind, Category>::update(EvaluationGraph<Kind>& graph, const StateDelta& delta, runir::kr::relational::Workspace& workspace)
{
    return std::visit(
        [&](auto& evaluator)
        {
            evaluator.value.clear_delta();
            return evaluator.update(graph, delta, workspace);
        },
        m_evaluator);
}

}  // namespace runir::kr::description_logic::semantics::incremental::detail

#endif
