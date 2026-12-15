// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_EVALUATION_DETAIL_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_EVALUATION_DETAIL_HPP_

#include "runir/kr/dl/syntax/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/object_rows.hpp"
#include "runir/kr/dl/syntax/query_view.hpp"
#include "runir/kr/dl/semantics/builder.hpp"
#include "runir/kr/dl/semantics/datalog_feature.hpp"
#include "runir/kr/dl/semantics/denotation_builder.hpp"
#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/dl/semantics/denotation_view.hpp"
#include "runir/kr/dl/semantics/distance_evaluation.hpp"
#include "runir/kr/dl/semantics/evaluation.hpp"
#include "runir/kr/dl/semantics/evaluation_detail.hpp"
#include "runir/kr/dl/semantics/incremental/declarations.hpp"
#include "runir/kr/dl/semantics/incremental/delta.hpp"
#include "runir/kr/dl/semantics/incremental/denotation_delta.hpp"
#include "runir/kr/dl/semantics/interning.hpp"
#include "runir/kr/dl/semantics/query_evaluation.hpp"
#include "runir/kr/dl/semantics/state_evaluation_context.hpp"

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
#include <runir/kr/relational/semantics/incremental/distance.hpp>
#include <runir/kr/relational/semantics/incremental/generic_join.hpp>
#include <runir/kr/relational/semantics/incremental/join.hpp>
#include <runir/kr/relational/semantics/incremental/min_distance.hpp>
#include <runir/kr/relational/semantics/incremental/projection.hpp>
#include <runir/kr/relational/semantics/incremental/query.hpp>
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

namespace runir::kr::dl::semantics::incremental::detail
{

/// Retained storage shared by constructor-specific update operations.
/// Set each affected element to its final membership, avoiding transient deltas.
template<CategoryTag Category>
class DenotationState;

template<ConceptOrRoleTag Category>
class DenotationState<Category>
{
    urd::builder<Denotation<Category>, runir::kr::dl::semantics::DenotationRepository> m_result;
    DenotationDelta<Category> m_delta;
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

template<BooleanOrNumericalTag Category>
class DenotationState<Category>
{
    urd::builder<Denotation<Category>, runir::kr::dl::semantics::DenotationRepository> m_result;
    bool m_changed = false;

public:
    void initialize(DenotationElementView<Category> value) noexcept
    {
        m_result.initialize(value);
        clear_delta();
    }

    void clear_delta() noexcept { m_changed = false; }

    [[nodiscard]] const auto& builder() const noexcept { return m_result; }

    [[nodiscard]] auto get_value() const noexcept { return m_result.value; }

    [[nodiscard]] bool changed() const noexcept { return m_changed; }

    void assign(DenotationView<Category> source, RecordStorage&, const DenotationRepository&) { initialize(source.value()); }

    void assign(DenotationBuilderView<Category> source, RecordStorage&, const DenotationRepository&) { initialize(source.value()); }

    void set(DenotationElementView<Category> value) noexcept
    {
        m_changed = m_result.get() != value;
        m_result.get() = value;
    }

    [[nodiscard]] DenotationBuilderView<Category> result(const DenotationRepository& repository) const noexcept { return urd::resolve(m_result, repository); }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category>
struct ArgumentEvaluator
{
    ArgumentIdentifier<Category> identifier;
    DenotationState<Category> value;

    explicit ArgumentEvaluator(ArgumentIdentifier<Category> identifier_) : identifier(identifier_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    { value.assign(argument_value(context, identifier), graph.records(), graph.denotations()); }

    void update(EvaluationGraph<Kind>&, const Delta&, runir::kr::relational::Workspace&) {}
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category, tyr::formalism::FactKind Fact>
struct AtomicEvaluator
{
    tyr::formalism::PredicateView<Fact> predicate;
    bool polarity = true;  ///< a Boolean atom's; a concept or role atom is the state's atoms of its predicate
    DenotationState<Category> value;

    explicit AtomicEvaluator(tyr::formalism::PredicateView<Fact> predicate_)
        requires ConceptOrRoleTag<Category>
        : predicate(predicate_)
    {
    }

    AtomicEvaluator(tyr::formalism::PredicateView<Fact> predicate_, bool polarity_)
        requires std::same_as<Category, BooleanTag>
        : predicate(predicate_), polarity(polarity_)
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    {
        if (!graph.repository().contains(predicate))
            throw std::invalid_argument("Incremental DL: predicate does not belong to the task repository.");
        if constexpr (std::same_as<Category, BooleanTag>)
        {
            bool present = false;
            for ([[maybe_unused]] const auto atom : context.state().atoms(predicate))
                present = true;
            value.set(present == polarity);
        }
        else
        {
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
    }

    void update(EvaluationGraph<Kind>&, const Delta& delta, runir::kr::relational::Workspace&)
    {
        if constexpr (std::same_as<Fact, tyr::formalism::FluentTag>)
            update_atoms(delta.added.fluent_atoms, delta.removed.fluent_atoms);
        else
            update_atoms(delta.added.derived_atoms, delta.removed.derived_atoms);
    }

private:
    static DenotationElementView<Category> atom_element(tyr::formalism::AtomView<tyr::GroundTag, Fact> atom)
        requires ConceptOrRoleTag<Category>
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
        // A Boolean atom has no element, so only the concept and role branches read the atom.
        const auto present = [&]([[maybe_unused]] auto atom)
        {
            if constexpr (std::same_as<Category, BooleanTag>)
                return value.get_value() == polarity;
            else
                return value.contains(atom_element(atom));
        };
        const auto change = [&]([[maybe_unused]] auto atom, bool is_present)
        {
            if constexpr (std::same_as<Category, BooleanTag>)
                value.set(is_present == polarity);
            else
                value.set(atom_element(atom), is_present);
        };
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

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind>
struct CountEvaluator
{
    std::variant<EvaluationIndex<ConceptTag>, EvaluationIndex<RoleTag>, QueryEvaluationIndex> child;
    DenotationState<NumericalTag> value;

    explicit CountEvaluator(std::variant<EvaluationIndex<ConceptTag>, EvaluationIndex<RoleTag>, QueryEvaluationIndex> child_) : child(child_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        value.set(ygg::to_uint_t(std::visit([&](auto index) { return graph.cardinality(index); }, child)));
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        value.set(std::visit(
            [&](auto index)
            {
                const auto [added, removed] = graph.change(index).change();
                // The numerical result retains the count; only net membership changes are needed.
                const auto remaining = static_cast<size_t>(value.get_value()) - change_size(removed);
                return ygg::to_uint_t(remaining + change_size(added));
            },
            child));
    }
};

/// n_value: the least value in the one column of the child query, read anew from its result when its rows change.
template<tyr::TaskKind Kind>
struct ValueEvaluator
{
    QueryEvaluationIndex child;
    DenotationState<NumericalTag> value;

    explicit ValueEvaluator(QueryEvaluationIndex child_) : child(child_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { value.set(semantics::detail::least_value(graph.result(child))); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        const auto [added, removed] = graph.change(child).change();
        if (!added.rows().empty() || !removed.rows().empty())
            value.set(semantics::detail::least_value(graph.result(child)));
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

/// Maintains a dynamic predicate's complete tuples without repository publication.
/// The planning repository must outlive this evaluator. Results and row deltas
/// are borrowed until the next mutation; consume the delta before updating again.
/// Reinitialize dynamic evaluators on invocation changes, retaining task-static results.
/// After an initialization or update fails during mutation, initialize before reuse.
template<tyr::formalism::FactKind Fact>
    requires(std::same_as<Fact, tyr::formalism::FluentTag> || std::same_as<Fact, tyr::formalism::DerivedTag>)
class AtomicQueryEvaluator
{
    tyr::formalism::PredicateView<Fact> m_predicate;
    bool m_initialized = false;
    urd::handle<ygg::FreeScratchRelation> m_result;
    runir::kr::relational::incremental::Delta m_delta;
    urd::Store<urd::sequence<ygg::Value>> m_row;

public:
    /// Its relations are drawn from `scratch`, which must outlive it.
    template<typename C>
    AtomicQueryEvaluator(ygg::FreeScratchRelations& scratch, urd::index_view<Query<AtomicStateTag<Fact>>, C> query);

    /// Replace the baseline from a completed state, retaining buffers and clearing the last delta.
    template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> State>
    void initialize(const State& state);

    /// Actual, disjoint atom changes from the initialized task. Other predicates are ignored.
    /// Additions must be absent and removals present in the current result.
    void update(std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> added, std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> removed);

    [[nodiscard]] ygg::FreeRelationBuilderView result() const& noexcept { return m_result->view(); }

    [[nodiscard]] ygg::FreeRelationBuilderView result() const&& = delete;

    [[nodiscard]] const runir::kr::relational::incremental::Delta& delta() const& noexcept { return m_delta; }

    [[nodiscard]] const runir::kr::relational::incremental::Delta& delta() const&& = delete;
};

template<tyr::formalism::FactKind Fact>
    requires(std::same_as<Fact, tyr::formalism::FluentTag> || std::same_as<Fact, tyr::formalism::DerivedTag>)
template<typename C>
AtomicQueryEvaluator<Fact>::AtomicQueryEvaluator(ygg::FreeScratchRelations& scratch, urd::index_view<Query<AtomicStateTag<Fact>>, C> query) :
    m_predicate(query.predicate()),
    m_result(scratch.draw(query.schema())),
    m_delta(scratch, query.schema())
{
}

template<tyr::formalism::FactKind Fact>
    requires(std::same_as<Fact, tyr::formalism::FluentTag> || std::same_as<Fact, tyr::formalism::DerivedTag>)
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> State>
void AtomicQueryEvaluator<Fact>::initialize(const State& state)
{
    if (!state.context().task()->repository()->contains(m_predicate))
        throw std::invalid_argument("Incremental atomic query: predicate does not belong to the task repository.");
    m_initialized = false;
    m_result->clear();
    m_delta.clear();
    for (const auto atom : state.atoms(m_predicate))
        m_result->insert(encode_object_row(atom.row().values(), m_row));
    m_initialized = true;
}

template<tyr::formalism::FactKind Fact>
    requires(std::same_as<Fact, tyr::formalism::FluentTag> || std::same_as<Fact, tyr::formalism::DerivedTag>)
void AtomicQueryEvaluator<Fact>::update(std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> added,
                                        std::span<const tyr::formalism::AtomView<tyr::GroundTag, Fact>> removed)
{
    if (!std::exchange(m_initialized, false))
        throw std::logic_error("Incremental atomic query: initialize before updating.");
    m_delta.clear();

    // Check additions against the original result, so an atom cannot occur on both sides.
    for (const auto atom : added)
    {
        if (atom.predicate() != m_predicate)
            continue;
        const auto row = encode_object_row(atom.row().values(), m_row);
        if (m_result->view().contains(row))
            throw std::invalid_argument("Incremental atomic query: added atom is already present.");
        m_delta.added->insert(row);
    }
    for (const auto atom : removed)
    {
        if (atom.predicate() != m_predicate)
            continue;
        const auto row = encode_object_row(atom.row().values(), m_row);
        if (!m_result->erase(row))
            throw std::invalid_argument("Incremental atomic query: removed atom is absent.");
        m_delta.removed->insert(row);
    }
    const auto added_rows = m_delta.added->view();
    for (size_t i = 0; i < added_rows.rows().size(); ++i)
        ygg::with_values(added_rows.row(i), [this](const auto& values) { m_result->insert(values); });
    m_initialized = true;
}

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

using ObjectIndex = urd::index<tyr::formalism::Object>;

/// A maintained query result with the last update's exact delta.
struct QueryValue : runir::kr::relational::incremental::detail::QueryValue
{
    using runir::kr::relational::incremental::detail::QueryValue::QueryValue;

    ygg::FreeScratchRelation& clear()
    {
        m_result->clear();
        m_delta.clear();
        return *m_result;
    }
};

template<tyr::TaskKind Kind>
struct QueryStaticEvaluator : QueryValue
{
    QueryView<> expression;
    bool initialized = false;

    QueryStaticEvaluator(ygg::FreeScratchRelations& scratch_, QueryView<> expression_) : QueryValue(scratch_, schema_of(expression_)), expression(expression_)
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>&, Context& context)
    {
        if (!initialized)
        {
            auto& result_rows = this->clear();
            auto output = context.for_result(true);
            std::visit([&](auto concrete) { semantics::detail::evaluate_query<Kind>(concrete, output, result_rows); }, expression.variant());
            initialized = true;
        }
        this->m_delta.clear();
    }

    void update(EvaluationGraph<Kind>&, const Delta&, runir::kr::relational::Workspace&) {}
};

template<tyr::TaskKind Kind, tyr::formalism::FactKind Fact>
struct QueryAtomicEvaluator : AtomicQueryEvaluator<Fact>
{
    QueryAtomicEvaluator(ygg::FreeScratchRelations& scratch, QueryView<AtomicStateTag<Fact>> expression) : AtomicQueryEvaluator<Fact>(scratch, expression) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>&, Context& context)
    { AtomicQueryEvaluator<Fact>::template initialize<Kind>(context.state()); }

    void update(EvaluationGraph<Kind>&, const Delta& delta, runir::kr::relational::Workspace&)
    {
        if constexpr (std::same_as<Fact, tyr::formalism::FluentTag>)
            AtomicQueryEvaluator<Fact>::update(delta.added.fluent_atoms, delta.removed.fluent_atoms);
        else
            AtomicQueryEvaluator<Fact>::update(delta.added.derived_atoms, delta.removed.derived_atoms);
    }
};

template<tyr::TaskKind Kind>
struct QueryProjectionEvaluator : runir::kr::relational::incremental::ProjectionEvaluator
{
    QueryEvaluationIndex argument;

    QueryProjectionEvaluator(ygg::FreeScratchRelations& scratch, QueryEvaluationIndex argument_, const urd::data<runir::kr::relational::ProjectionPlan>& plan) :
        runir::kr::relational::incremental::ProjectionEvaluator(scratch, plan),
        argument(argument_)
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    { runir::kr::relational::incremental::ProjectionEvaluator::initialize(graph.result(argument), context.workspace().database_workspace()); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace& workspace)
    { runir::kr::relational::incremental::ProjectionEvaluator::update(graph.change(argument).change(), workspace); }
};

template<tyr::TaskKind Kind>
struct QueryJoinEvaluator : runir::kr::relational::incremental::JoinEvaluator
{
    QueryEvaluationIndex lhs;
    QueryEvaluationIndex rhs;

    QueryJoinEvaluator(ygg::FreeScratchRelations& scratch,
                       QueryEvaluationIndex lhs_,
                       QueryEvaluationIndex rhs_,
                       const urd::data<runir::kr::relational::JoinPlan>& plan) :
        runir::kr::relational::incremental::JoinEvaluator(scratch, plan),
        lhs(lhs_),
        rhs(rhs_)
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    { runir::kr::relational::incremental::JoinEvaluator::initialize(graph.result(lhs), graph.result(rhs), context.workspace().database_workspace()); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace& workspace)
    { runir::kr::relational::incremental::JoinEvaluator::update(graph.change(lhs).change(), graph.change(rhs).change(), workspace); }
};

template<tyr::TaskKind Kind>
struct QueryGenericJoinEvaluator : runir::kr::relational::incremental::GenericJoinEvaluator
{
    urd::Store<urd::sequence<QueryEvaluationIndex>> args;

    QueryGenericJoinEvaluator(ygg::FreeScratchRelations& scratch,
                              urd::Store<urd::sequence<QueryEvaluationIndex>> args_,
                              const urd::data<runir::kr::relational::GenericJoinPlan>& plan) :
        runir::kr::relational::incremental::GenericJoinEvaluator(scratch, plan),
        args(std::move(args_))
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        runir::kr::relational::incremental::GenericJoinEvaluator::initialize(
            args | std::views::transform([&](QueryEvaluationIndex arg) { return graph.result(arg); }));
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        runir::kr::relational::incremental::GenericJoinEvaluator::update(
            args | std::views::transform([&](QueryEvaluationIndex arg) { return graph.change(arg).change(); }));
    }
};

template<tyr::TaskKind Kind, ConceptOrRoleTag Category>
struct QueryFromDenotationEvaluator : QueryValue
{
    EvaluationIndex<Category> argument;

    QueryFromDenotationEvaluator(ygg::FreeScratchRelations& scratch_, EvaluationIndex<Category> argument_, std::span<const ygg::ColumnLayout> columns) :
        QueryValue(scratch_, columns),
        argument(argument_)
    {
    }

    void set_element(DenotationElementView<Category> element, bool present)
    {
        if constexpr (std::same_as<Category, ConceptTag>)
            this->set(std::array<ygg::Value, 1> { ygg::encode_value<ygg::uint_t>(element.index().value) }, present);
        else
            this->set(std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(element.first.index().value),
                                                  ygg::encode_value<ygg::uint_t>(element.second.index().value) },
                      present);
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { semantics::detail::insert_denotation_rows<Category>(graph.result(argument), this->clear()); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        this->m_delta.clear();
        const auto& child_delta = graph.change(argument);
        for (const auto& element : child_delta.removed)
            set_element(element, false);
        for (const auto& element : child_delta.added)
            set_element(element, true);
    }
};

/// q_boolean and q_numerical: the row of the scalar's value, replaced when the value changes.
template<tyr::TaskKind Kind, typename Category>
struct QueryFromScalarEvaluator : QueryValue
{
    EvaluationIndex<Category> argument;
    std::optional<ygg::uint_t> current;

    QueryFromScalarEvaluator(ygg::FreeScratchRelations& scratch_, EvaluationIndex<Category> argument_, std::span<const ygg::ColumnLayout> columns) :
        QueryValue(scratch_, columns),
        argument(argument_)
    {
    }

    /// The value as a row: Booleans are rows only when true.
    std::optional<ygg::uint_t> read(EvaluationGraph<Kind>& graph) const
    {
        const auto value = graph.result(argument).value();
        if constexpr (std::same_as<Category, BooleanTag>)
            return value ? std::optional<ygg::uint_t>(0) : std::nullopt;
        else
            return value;
    }

    void set_value(ygg::uint_t value, bool present)
    {
        if constexpr (std::same_as<Category, BooleanTag>)
            this->set(std::span<const ygg::Value> {}, present);
        else
            this->set(std::array<ygg::Value, 1> { ygg::encode_value(value) }, present);
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        this->clear();
        current = read(graph);
        if (current)
            set_value(*current, true);
        this->m_delta.clear();
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        this->m_delta.clear();
        const auto next = read(graph);
        if (next == current)
            return;
        if (current)
            set_value(*current, false);
        if (next)
            set_value(*next, true);
        current = next;
    }
};

template<tyr::TaskKind Kind, typename Tag>
struct QuerySetCombinationEvaluator : QueryValue
{
    QueryEvaluationIndex lhs;
    QueryEvaluationIndex rhs;

    QuerySetCombinationEvaluator(ygg::FreeScratchRelations& scratch_,
                                 QueryEvaluationIndex lhs_,
                                 QueryEvaluationIndex rhs_,
                                 std::span<const ygg::ColumnLayout> columns) :
        QueryValue(scratch_, columns),
        lhs(lhs_),
        rhs(rhs_)
    {
    }

    template<ygg::RelationViewConcept<ygg::Schema> Rows, std::invocable<decltype(std::declval<const Rows&>().row(0)), bool> Emit>
    void evaluate_rows(EvaluationGraph<Kind>& graph, const Rows& rows, Emit emit)
    {
        const auto left_operand = graph.result(lhs);
        const auto right_operand = graph.result(rhs);
        for (size_t i = 0; i < rows.rows().size(); ++i)
        {
            const auto row = rows.row(i);
            const auto present = ygg::with_values(row,
                                                  [&](const auto& values)
                                                  {
                                                      return std::same_as<Tag, QueryUnionTag> ?
                                                                 left_operand.contains(values) || right_operand.contains(values) :
                                                                 left_operand.contains(values) && !right_operand.contains(values);
                                                  });
            // Children hold their final contents: a row mentioned by both
            // deltas must not produce a temporary removal/addition pair.
            emit(row, present);
        }
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        auto& output = this->clear();
        const auto emit = [&output](auto row, bool present)
        {
            if (present)
                ygg::with_values(row, [&output](const auto& values) { output.insert(values); });
        };
        evaluate_rows(graph, graph.result(lhs), emit);
        if constexpr (std::same_as<Tag, QueryUnionTag>)
            evaluate_rows(graph, graph.result(rhs), emit);
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        this->m_delta.clear();
        const auto [left_added, left_removed] = graph.change(lhs).change();
        const auto [right_added, right_removed] = graph.change(rhs).change();
        const auto emit = [this](auto row, bool present) { ygg::with_values(row, [this, present](const auto& values) { this->set(values, present); }); };
        evaluate_rows(graph, left_added, emit);
        evaluate_rows(graph, left_removed, emit);
        evaluate_rows(graph, right_added, emit);
        evaluate_rows(graph, right_removed, emit);
    }
};

template<tyr::TaskKind Kind, typename Tag>
struct QuerySelectionEvaluator : QueryValue
{
    QueryEvaluationIndex argument;
    QueryView<Tag> expression;

    QuerySelectionEvaluator(ygg::FreeScratchRelations& scratch_, QueryEvaluationIndex argument_, QueryView<Tag> expression_) :
        QueryValue(scratch_, expression_.schema()),
        argument(argument_),
        expression(expression_)
    {
    }

    template<ygg::RelationViewConcept<ygg::Schema> Rows, std::invocable<decltype(std::declval<const Rows&>().row(0))> Emit>
    void evaluate_rows(const Rows& rows, Emit emit)
    {
        for (size_t i = 0; i < rows.rows().size(); ++i)
        {
            const auto row = rows.row(i);
            if constexpr (std::same_as<Tag, QuerySelectEqualTag>)
            {
                const auto& plan = expression.plan();
                if (ygg::value_of(row, plan.left_position) != ygg::value_of(row, plan.right_position))
                    continue;
            }
            else if constexpr (std::same_as<Tag, QuerySelectValueTag>)
            {
                const auto& plan = expression.plan();
                if (ygg::value_of(row, plan.position) != plan.value)
                    continue;
            }
            emit(row);
        }
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        auto& output = this->clear();
        evaluate_rows(graph.result(argument), [&output](auto row) { ygg::with_values(row, [&output](const auto& values) { output.insert(values); }); });
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        this->m_delta.clear();
        const auto [added, removed] = graph.change(argument).change();
        evaluate_rows(removed, [this](auto row) { ygg::with_values(row, [this](const auto& values) { this->set(values, false); }); });
        evaluate_rows(added, [this](auto row) { ygg::with_values(row, [this](const auto& values) { this->set(values, true); }); });
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

/// A Datalog program, as a node without a query expression that the program's q_head nodes depend on: it maintains the
/// program's heads (a DatalogFeature, as in full evaluation) from its input queries, initialized from their results and
/// updated from their exact changes. Its own result has no columns; heads read the feature.
template<tyr::TaskKind Kind>
struct QueryProgramEvaluator : QueryValue
{
    DatalogProgramView program;
    urd::Store<urd::sequence<QueryEvaluationIndex>> inputs;  ///< The graph node of each input slot.
    DatalogFeature feature;

    QueryProgramEvaluator(DatalogProgramView program_, GraphBuilder<Kind>& graph, urd::Store<urd::sequence<ygg::uint_t>>& dependencies) :
        QueryValue(graph.scratch(), std::span<const ygg::ColumnLayout>()),
        program(program_),
        feature(make_datalog_feature(graph.scratch(), program_))
    {
        for (const auto input : program.inputs())
            inputs.push_back(graph.prepare(input, dependencies));
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        feature.evaluator.initialize(inputs | std::views::transform([&](QueryEvaluationIndex input) { return graph.result(input); }));
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        feature.evaluator.update(inputs | std::views::transform([&](QueryEvaluationIndex input) { return graph.change(input).change(); }));
    }
};

/// q_head: the rows of a head of its program's node, in the query's columns (the same values, other labels and types).
template<tyr::TaskKind Kind>
struct QueryHeadEvaluator : QueryValue
{
    QueryEvaluationIndex program;
    urd::index<runir::kr::datalog::Relation> relation;
    urd::Store<urd::sequence<ygg::Value>> values;  ///< A head row's values.

    QueryHeadEvaluator(ygg::FreeScratchRelations& scratch_,
                       QueryView<QueryHeadTag> expression,
                       GraphBuilder<Kind>& graph,
                       urd::Store<urd::sequence<ygg::uint_t>>& dependencies) :
        QueryValue(scratch_, expression.schema()),
        program(graph.prepare_program(expression.program(), dependencies)),
        relation(expression.relation().index())
    {
    }

    /// Calls f(values) for each row of a relation, its values (which the query's columns hold).
    template<typename Relation, typename F>
    void for_each_row(const Relation& rows, const F& f)
    {
        for (const auto& held : rows.rows())
            ygg::with_values(held,
                             [&](const auto& stored)
                             {
                                 values.clear();
                                 for (const auto value : stored)
                                     values.push_back(value);
                                 f(std::span<const ygg::Value>(values));
                             });
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        auto& rows = this->clear();
        const auto& feature = graph.program(program).feature;
        const auto head = feature.evaluator.result(feature.output(relation));
        for_each_row(head, [&](std::span<const ygg::Value> row) { rows.insert(row); });
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        this->m_delta.clear();
        const auto& feature = graph.program(program).feature;
        const auto [added, removed] = feature.evaluator.delta(feature.output(relation)).change();
        for_each_row(removed, [&](std::span<const ygg::Value> row) { this->set(row, false); });
        for_each_row(added, [&](std::span<const ygg::Value> row) { this->set(row, true); });
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

/// The graph node of a distance argument (sources, edges or targets), lifted into `columns`.
template<tyr::TaskKind Kind, typename Argument>
QueryEvaluationIndex
prepare_argument(Argument argument, std::span<const ygg::ColumnLayout> columns, GraphBuilder<Kind>& graph, urd::Store<urd::sequence<ygg::uint_t>>& dependencies)
{
    return std::visit([&](auto child) { return graph.prepare_relation(child, columns, dependencies); }, argument);
}

/// Distances over role edges: every argument is a relation in the graph (a query, or a concept or role lifted by the
/// graph), and yggdrasil maintains the minimum distance over the materialized edges (Ramalingam & Reps, "An
/// Incremental Algorithm for a Generalization of the Shortest-Path Problem", J. Algorithms 21, 1996).
template<tyr::TaskKind Kind>
struct RoleEdgeDistanceEvaluator
{
    QueryEvaluationIndex sources;
    QueryEvaluationIndex edges;
    QueryEvaluationIndex targets;
    runir::kr::relational::incremental::SourceMinDistance operation;
    DenotationState<NumericalTag> value;

    RoleEdgeDistanceEvaluator(NumericalView<DistanceTag> expression, GraphBuilder<Kind>& graph, urd::Store<urd::sequence<ygg::uint_t>>& dependencies) :
        sources(prepare_argument(expression.sources(), expression.plan().source_columns, graph, dependencies)),
        edges(prepare_argument(expression.edges(), expression.plan().edge_columns, graph, dependencies)),
        targets(prepare_argument(expression.targets(), expression.plan().target_columns, graph, dependencies)),
        operation(graph.scratch(), expression.plan())
    {
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        operation.initialize(graph.result(sources), graph.result(edges), graph.result(targets));
        value.set(operation.result());
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        operation.update(graph.change(sources).change(), graph.change(edges).change(), graph.change(targets).change());
        value.set(operation.result());
    }
};

/// Distances over query edges: the graph maintains the arguments and the edge query's input slots, and
/// runir::kr::relational::incremental::MinDistance evaluates the edges on demand from them, so the edge relation, which for
/// pair vertices grows with |vertices| x degree, is never materialized.
template<tyr::TaskKind Kind>
struct QueryEdgeDistanceEvaluator
{
    using Distance = runir::kr::relational::incremental::MinDistance<heuristics::ProjectionHeuristic>;

    NumericalView<DistanceTag> expression;
    QueryView<> edges;  ///< The edge argument of expression.
    QueryEvaluationIndex sources;
    QueryEvaluationIndex targets;
    DistanceFeature<Distance> feature;
    urd::Store<urd::sequence<QueryEvaluationIndex>> slots;     ///< The graph node of each input slot.
    std::optional<heuristics::ProjectionHeuristic> heuristic;  ///< Built at the first initialize(), from the bound leaves.
    DenotationState<NumericalTag> value;
    urd::Store<urd::set<size_t>, urd::dense> slot_changed;  ///< The slots update()'s delta changed; kept to avoid allocations.

    /// `edges_` is the edge argument of `expression_`.
    QueryEdgeDistanceEvaluator(NumericalView<DistanceTag> expression_,
                               QueryView<> edges_,
                               GraphBuilder<Kind>& graph,
                               urd::Store<urd::sequence<ygg::uint_t>>& dependencies) :
        expression(expression_),
        edges(edges_),
        sources(prepare_argument(expression_.sources(), expression_.plan().source_columns, graph, dependencies)),
        targets(prepare_argument(expression_.targets(), expression_.plan().target_columns, graph, dependencies)),
        feature(semantics::detail::make_distance_feature<Distance>(graph.scratch(), expression_.plan(), edges_))
    {
        for (const auto& slot : feature.slots)
            slots.push_back(visit_slot<>(slot, edges.context(), [&](auto argument) { return graph.prepare_relation(argument, slot.columns, dependencies); }));
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    {
        feature.distance.bind(input(graph));
        if (!heuristic)
            heuristic = semantics::detail::make_heuristic(graph.scratch(),
                                                          feature,
                                                          expression.plan(),
                                                          semantics::detail::num_objects<Kind>(context),
                                                          [&](size_t slot) { return feature.distance.input(slot); });
        set_targets(graph);
        evaluate(graph);
    }

    /// The children's deltas are exact (IncrementalEvaluation): they are the slots' changes, unchanged arguments and
    /// slots leave the distance unchanged, and unchanged targets leave the search and the heuristic's tables valid.
    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        slot_changed.clear();
        for (size_t slot = 0; slot < slots.size(); ++slot)
            if (modified(graph, slots[slot]))
                slot_changed.insert(slot);
        const auto targets_changed = modified(graph, targets);
        if (!targets_changed && !modified(graph, sources) && slot_changed.empty())
        {
            value.clear_delta();
            return;
        }
        feature.distance.update(
            [&](size_t slot)
            {
                // The slot's change as SlotChanges reads it: views `added` and `removed`.
                struct Change
                {
                    ygg::FreeRelationBuilderView added;
                    ygg::FreeRelationBuilderView removed;
                };
                const auto [added, removed] = graph.change(slots[slot]).change();
                return Change { added, removed };
            },
            slot_changed);
        if (targets_changed)
            set_targets(graph);
        evaluate(graph);
    }

private:
    [[nodiscard]] auto input(const EvaluationGraph<Kind>& graph) const
    {
        return [this, &graph](size_t slot) { return graph.result(slots[slot]); };
    }

    static bool modified(const EvaluationGraph<Kind>& graph, QueryEvaluationIndex index)
    { return !graph.change(index).added->view().rows().empty() || !graph.change(index).removed->view().rows().empty(); }

    void set_targets(const EvaluationGraph<Kind>& graph)
    {
        URD_ASSUME(heuristic.has_value());  // Built by initialize(), which precedes every update().
        feature.distance.set_targets(graph.result(targets));
        heuristic->update(graph.result(targets));
    }

    void evaluate(const EvaluationGraph<Kind>& graph)
    {
        URD_ASSUME(heuristic.has_value());  // Built by initialize(), which precedes every update().
        value.set(feature.distance.min_distance(graph.result(sources), *heuristic));
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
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
                      urd::builder<Denotation<ConceptTag>, runir::kr::dl::semantics::DenotationRepository>& row,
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

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

/// Scratch shared by sequential constructor updates; no denotation owns it. Its denotations' words, and those of the
/// results it initializes, are drawn from `records` and read through `denotations` (the graph's).
struct SetOperationWorkspace
{
    RecordStorage* records = nullptr;
    const DenotationRepository* denotations = nullptr;
    MarkedRows rows { urd::layer { 0 } };
    ygg::uint_t num_objects = 0;
    urd::builder<Denotation<ConceptTag>, runir::kr::dl::semantics::DenotationRepository> row;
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

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

template<ConceptOrRoleTag Category, std::invocable<DenotationElementView<Category>> Function>
void for_changed(const DenotationDelta<Category>& delta, Function function)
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

inline void mark_sources(SetOperationWorkspace& workspace, const DenotationDelta<RoleTag>& delta)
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
void mark_predecessors(SetOperationWorkspace& workspace, DenotationBuilderView<RoleTag> role, const DenotationDelta<Category>& delta)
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
                   const urd::builder<Denotation<RoleTag>, runir::kr::dl::semantics::DenotationRepository>& result,
                   DenotationBuilderView<RoleTag> role,
                   SetOperationWorkspace& workspace,
                   Emit emit)
{ evaluate_closure(Tag {}, urd::resolve(result, *workspace.denotations), role, workspace.rows, workspace.row, workspace.closure, emit); }

template<ConceptOrRoleTag Category>
void initialize_set(IntersectionTag,
                    DenotationState<Category>& output,
                    DenotationBuilderView<Category> lhs,
                    const DenotationDelta<Category>&,
                    DenotationBuilderView<Category> rhs,
                    const DenotationDelta<Category>&,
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
                const DenotationDelta<Category>& lhs_delta,
                DenotationBuilderView<Category> rhs,
                const DenotationDelta<Category>& rhs_delta,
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
                    const DenotationDelta<Category>&,
                    DenotationBuilderView<Category> rhs,
                    const DenotationDelta<Category>&,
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
                const DenotationDelta<Category>& lhs_delta,
                DenotationBuilderView<Category> rhs,
                const DenotationDelta<Category>& rhs_delta,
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
                           const DenotationDelta<ConceptTag>&,
                           SetOperationWorkspace& workspace)
{ output.assign(input, *workspace.records, *workspace.denotations).flip(); }

inline void update_set(NegationTag,
                       DenotationState<ConceptTag>& output,
                       DenotationBuilderView<ConceptTag> input,
                       const DenotationDelta<ConceptTag>& delta,
                       SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    for_changed(delta, [&](auto value) { output.set(value, !contains(input, value)); });
}

inline void initialize_set(ComplementTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<RoleTag> input,
                           const DenotationDelta<RoleTag>&,
                           SetOperationWorkspace& workspace)
{ output.assign(input, *workspace.records, *workspace.denotations).flip(); }

inline void update_set(ComplementTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<RoleTag> input,
                       const DenotationDelta<RoleTag>& delta,
                       SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    for_changed(delta, [&](auto value) { output.set(value, !contains(input, value)); });
}

inline void initialize_set(InverseTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<RoleTag> input,
                           const DenotationDelta<RoleTag>&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(input.num_objects(), *workspace.records, *workspace.denotations);
    for (const auto [source, target] : input.indices())
        result.set(target, source, true);
}

inline void update_set(InverseTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<RoleTag> input,
                       const DenotationDelta<RoleTag>& delta,
                       SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    for_changed(delta, [&](auto edge) { output.set({ edge.second, edge.first }, contains(input, edge)); });
}

inline void initialize_set(IdentityTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<ConceptTag> input,
                           const DenotationDelta<ConceptTag>&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(input.num_objects(), *workspace.records, *workspace.denotations);
    for (const auto object : input.indices())
        result.set(object, object, true);
}

inline void update_set(IdentityTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<ConceptTag> input,
                       const DenotationDelta<ConceptTag>& delta,
                       SetOperationWorkspace& /*workspace*/)
{
    output.clear_delta();
    for_changed(delta, [&](auto object) { output.set({ object, object }, contains(input, object)); });
}

inline void initialize_set(RestrictionTag,
                           DenotationState<RoleTag>& output,
                           DenotationBuilderView<RoleTag> role,
                           const DenotationDelta<RoleTag>&,
                           DenotationBuilderView<ConceptTag> concept_,
                           const DenotationDelta<ConceptTag>&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(role.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(RestrictionTag {}, role, concept_, workspace, [&](auto source, auto row) { semantics::assign_row(result, source, row); });
}

inline void update_set(RestrictionTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<RoleTag> role,
                       const DenotationDelta<RoleTag>& role_delta,
                       DenotationBuilderView<ConceptTag> concept_,
                       const DenotationDelta<ConceptTag>& concept_delta,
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
                    const DenotationDelta<RoleTag>&,
                    DenotationBuilderView<ConceptTag> concept_,
                    const DenotationDelta<ConceptTag>&,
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
                const DenotationDelta<RoleTag>& role_delta,
                DenotationBuilderView<ConceptTag> concept_,
                const DenotationDelta<ConceptTag>& concept_delta,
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
                    const DenotationDelta<RoleTag>&,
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
                const DenotationDelta<RoleTag>& delta,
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
                    const DenotationDelta<RoleTag>&,
                    DenotationBuilderView<ConceptTag> concept_,
                    const DenotationDelta<ConceptTag>&,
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
                const DenotationDelta<RoleTag>& role_delta,
                DenotationBuilderView<ConceptTag> concept_,
                const DenotationDelta<ConceptTag>& concept_delta,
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
                    const DenotationDelta<RoleTag>&,
                    DenotationBuilderView<RoleTag> rhs,
                    const DenotationDelta<RoleTag>&,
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
                const DenotationDelta<RoleTag>& lhs_delta,
                DenotationBuilderView<RoleTag> rhs,
                const DenotationDelta<RoleTag>& rhs_delta,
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
                    const DenotationDelta<RoleTag>&,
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
                const DenotationDelta<RoleTag>& delta,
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
                           const DenotationDelta<RoleTag>&,
                           DenotationBuilderView<RoleTag> rhs,
                           const DenotationDelta<RoleTag>&,
                           SetOperationWorkspace& workspace)
{
    auto& result = output.initialize(lhs.num_objects(), *workspace.records, *workspace.denotations);
    workspace.mark_all();
    evaluate_rows(CompositionTag {}, lhs, rhs, workspace, [&](auto source, auto row) { semantics::assign_row(result, source, row); });
}

inline void update_set(CompositionTag,
                       DenotationState<RoleTag>& output,
                       DenotationBuilderView<RoleTag> lhs,
                       const DenotationDelta<RoleTag>& lhs_delta,
                       DenotationBuilderView<RoleTag> rhs,
                       const DenotationDelta<RoleTag>& rhs_delta,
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
                    const DenotationDelta<RoleTag>&,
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
                const DenotationDelta<RoleTag>& delta,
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

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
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

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    { update_set(RoleFillersTag {}, value, graph.result(role), graph.change(role), expression.objects(), graph.set_workspace()); }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind>
struct NonemptyEvaluator
{
    std::variant<EvaluationIndex<ConceptTag>, EvaluationIndex<RoleTag>, QueryEvaluationIndex> child;
    DenotationState<BooleanTag> value;

    explicit NonemptyEvaluator(std::variant<EvaluationIndex<ConceptTag>, EvaluationIndex<RoleTag>, QueryEvaluationIndex> child_) : child(child_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    {
        value.set(std::visit([&](auto index) { return graph.nonempty(index); }, child));
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    {
        value.set(std::visit(
            [&](auto index)
            {
                const auto [added, removed] = graph.change(index).change();
                if (change_size(added) != 0)
                    return true;
                if (change_size(removed) == 0)
                    return value.get_value();
                return graph.nonempty(index);
            },
            child));
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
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

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    { update_set(Tag {}, value, graph.result(role), graph.change(role), threshold, graph.set_workspace()); }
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

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    { update_set(Tag {}, value, graph.result(role), graph.change(role), graph.result(qualifier), graph.change(qualifier), threshold, graph.set_workspace()); }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category>
struct ProjectionEvaluator
{
    QueryEvaluationIndex child;
    runir::kr::relational::incremental::ProjectionEvaluator operation;
    DenotationState<Category> value;

    ProjectionEvaluator(ygg::FreeScratchRelations& scratch, QueryEvaluationIndex child_, const urd::data<runir::kr::relational::ProjectionPlan>& plan) :
        child(child_),
        operation(scratch, plan)
    {
    }

    static void set_row(urd::builder<Denotation<Category>, runir::kr::dl::semantics::DenotationRepository>& builder, const auto& row, bool present)
    {
        using ObjectIndex = urd::index<tyr::formalism::Object>;
        if constexpr (std::same_as<Category, ConceptTag>)
            builder.set(ObjectIndex(ygg::decode_value<ygg::uint_t>(ygg::value_of(row, 0))), present);
        else
            builder.set(ObjectIndex(ygg::decode_value<ygg::uint_t>(ygg::value_of(row, 0))),
                        ObjectIndex(ygg::decode_value<ygg::uint_t>(ygg::value_of(row, 1))),
                        present);
    }

    static void set_row(DenotationState<Category>& state, const auto& row, bool present, const tyr::formalism::Repository& repository)
    {
        using ObjectIndex = urd::index<tyr::formalism::Object>;
        if constexpr (std::same_as<Category, ConceptTag>)
            state.set(ObjectIndex(ygg::decode_value<ygg::uint_t>(ygg::value_of(row, 0))), present, repository);
        else
            state.set(ObjectIndex(ygg::decode_value<ygg::uint_t>(ygg::value_of(row, 0))),
                      ObjectIndex(ygg::decode_value<ygg::uint_t>(ygg::value_of(row, 1))),
                      present,
                      repository);
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    {
        auto& builder = value.initialize(semantics::detail::num_objects<Kind>(context), graph.records(), graph.denotations());
        operation.initialize(graph.result(child), context.workspace().database_workspace());
        const auto rows = operation.result();
        for (size_t i = 0; i < rows.rows().size(); ++i)
            set_row(builder, rows.row(i), true);
    }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace& workspace)
    {
        operation.update(graph.change(child).change(), workspace);
        const auto [added, removed] = operation.delta().change();
        for (size_t i = 0; i < removed.rows().size(); ++i)
            set_row(value, removed.row(i), false, graph.repository());
        for (size_t i = 0; i < added.rows().size(); ++i)
            set_row(value, added.row(i), true, graph.repository());
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category>
struct RegisterEvaluator
{
    RegisterIdentifier<Category> identifier;
    DenotationState<Category> value;

    explicit RegisterEvaluator(RegisterIdentifier<Category> identifier_) : identifier(identifier_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context)
    {
        auto& builder = value.initialize(semantics::detail::num_objects<Kind>(context), graph.records(), graph.denotations());
        const auto slot = register_value(context, identifier);
        if (slot)
        {
            if constexpr (std::same_as<Category, ConceptTag>)
                builder.set(slot.value().index(), true);
            else
                builder.set(slot.value().first.index(), slot.value().second.index(), true);
        }
    }

    void update(EvaluationGraph<Kind>&, const Delta& delta, runir::kr::relational::Workspace&)
    {
        if constexpr (std::same_as<Category, ConceptTag>)
            update_values(delta.added.concept_registers, delta.removed.concept_registers);
        else
            update_values(delta.added.role_registers, delta.removed.role_registers);
    }

private:
    void update_values(const urd::Store<urd::sequence<std::pair<RegisterIdentifier<Category>, DenotationElementView<Category>>>>& added,
                       const urd::Store<urd::sequence<std::pair<RegisterIdentifier<Category>, DenotationElementView<Category>>>>& removed)
    {
        for (const auto& [slot, element] : added)
            if (slot == identifier && value.contains(element))
                throw std::invalid_argument("Incremental DL: added register value is already present.");
        for (const auto& [slot, element] : removed)
            if (slot == identifier)
            {
                if (!value.contains(element))
                    throw std::invalid_argument("Incremental DL: removed register value is absent.");
                value.set(element, false);
            }
        for (const auto& [slot, element] : added)
            if (slot == identifier)
                value.set(element, true);
        // A valid register can exceed one member only after an addition.
        if (!value.delta().added.empty() && value.size() > 1)
            throw std::invalid_argument("Incremental DL: a register can hold at most one value.");
    }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

template<tyr::TaskKind Kind, CategoryTag Category, typename Tag, BooleanOrNumericalTag Input>
struct ScalarBinaryEvaluator
{
    EvaluationIndex<Input> left;
    EvaluationIndex<Input> right;
    DenotationState<Category> value;

    ScalarBinaryEvaluator(EvaluationIndex<Input> left_, EvaluationIndex<Input> right_) : left(left_), right(right_) {}

    void refresh(EvaluationGraph<Kind>& graph)
    {
        if constexpr (NumericalBinaryTag<Tag>)
            value.set(semantics::detail::apply_numerical_binary<Tag>(graph.result(left).value(), graph.result(right).value()));
        else if constexpr (LogicalBinaryTag<Tag>)
            value.set(semantics::detail::apply_logical_binary<Tag>(graph.result(left).value(), graph.result(right).value()));
        else
            value.set(semantics::detail::apply_comparison<Tag>(graph.result(left).value(), graph.result(right).value()));
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { refresh(graph); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&) { refresh(graph); }
};

template<tyr::TaskKind Kind>
struct LogicalNotEvaluator
{
    EvaluationIndex<BooleanTag> child;
    DenotationState<BooleanTag> value;

    explicit LogicalNotEvaluator(EvaluationIndex<BooleanTag> child_) : child(child_) {}

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context&)
    { value.set(!graph.result(child).value()); }

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&) { value.set(!graph.result(child).value()); }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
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

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    { update_set(Tag {}, value, graph.result(child), graph.change(child), graph.set_workspace()); }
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

    void update(EvaluationGraph<Kind>& graph, const Delta&, runir::kr::relational::Workspace&)
    { update_set(Tag {}, value, graph.result(lhs), graph.change(lhs), graph.result(rhs), graph.change(rhs), graph.set_workspace()); }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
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

    void update(EvaluationGraph<Kind>&, const Delta&, runir::kr::relational::Workspace&) {}
};

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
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
    void update(EvaluationGraph<Kind>& graph, const Delta& delta, runir::kr::relational::Workspace& workspace);

    [[nodiscard]] std::span<const ygg::uint_t> get_dependencies() const noexcept { return m_dependencies; }

    [[nodiscard]] DenotationBuilderView<Category> result(const DenotationRepository& repository) const { return state().result(repository); }

    [[nodiscard]] const auto& delta() const
        requires ConceptOrRoleTag<Category>
    { return state().delta(); }

    [[nodiscard]] size_t size() const
        requires ConceptOrRoleTag<Category>
    { return state().size(); }

    [[nodiscard]] bool changed() const
        requires BooleanOrNumericalTag<Category>
    { return state().changed(); }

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
                                                   FillersEvaluator<Kind>,
                                                   ProjectionEvaluator<Kind, Category>>;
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
                                                BinarySetEvaluator<Kind, Category, CompositionTag, RoleTag, RoleTag>,
                                                ProjectionEvaluator<Kind, Category>>;
    using BooleanOperations = boost::mp11::mp_list<AtomicEvaluator<Kind, Category, tyr::formalism::FluentTag>,
                                                   AtomicEvaluator<Kind, Category, tyr::formalism::DerivedTag>,
                                                   NonemptyEvaluator<Kind>,
                                                   LogicalNotEvaluator<Kind>,
                                                   ScalarBinaryEvaluator<Kind, Category, AndTag, BooleanTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, OrTag, BooleanTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, BooleanEqTag, BooleanTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, BooleanNeTag, BooleanTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, BooleanLtTag, BooleanTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, BooleanLeTag, BooleanTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, BooleanGtTag, BooleanTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, BooleanGeTag, BooleanTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, NumericalEqTag, NumericalTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, NumericalNeTag, NumericalTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, NumericalLtTag, NumericalTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, NumericalLeTag, NumericalTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, NumericalGtTag, NumericalTag>,
                                                   ScalarBinaryEvaluator<Kind, Category, NumericalGeTag, NumericalTag>>;
    using NumericalOperations = boost::mp11::mp_list<CountEvaluator<Kind>,
                                                     RoleEdgeDistanceEvaluator<Kind>,
                                                     QueryEdgeDistanceEvaluator<Kind>,
                                                     ValueEvaluator<Kind>,
                                                     ScalarBinaryEvaluator<Kind, Category, AddTag, NumericalTag>,
                                                     ScalarBinaryEvaluator<Kind, Category, SubTag, NumericalTag>,
                                                     ScalarBinaryEvaluator<Kind, Category, MulTag, NumericalTag>,
                                                     ScalarBinaryEvaluator<Kind, Category, DivTag, NumericalTag>,
                                                     ScalarBinaryEvaluator<Kind, Category, MinTag, NumericalTag>,
                                                     ScalarBinaryEvaluator<Kind, Category, MaxTag, NumericalTag>>;
    using Operations = std::conditional_t<std::same_as<Category, ConceptTag>,
                                          ConceptOperations,
                                          std::conditional_t<std::same_as<Category, RoleTag>,
                                                             RoleOperations,
                                                             std::conditional_t<std::same_as<Category, BooleanTag>, BooleanOperations, NumericalOperations>>>;
    using InvocationOperations =
        std::conditional_t<true,
                           std::conditional_t<ConceptOrRoleTag<Category>,
                                              boost::mp11::mp_list<RegisterEvaluator<Kind, Category>, ArgumentEvaluator<Kind, Category>>,
                                              boost::mp11::mp_list<ArgumentEvaluator<Kind, Category>>>,
                           boost::mp11::mp_list<>>;
    using Evaluators =
        boost::mp11::mp_apply<std::variant, boost::mp11::mp_append<boost::mp11::mp_list<StaticEvaluator<Kind, Category>>, Operations, InvocationOperations>>;

    ConstructorView<Category> m_expression;
    urd::Store<urd::sequence<ygg::uint_t>> m_dependencies;
    Evaluators m_evaluator;

    template<ConceptOrRoleTag Projected, typename C>
    Evaluators prepare(urd::index_view<QueryProjection<Projected>, C> expression, GraphBuilder<Kind>& graph)
    { return ProjectionEvaluator<Kind, Category>(graph.scratch(), graph.prepare(expression.operand(), m_dependencies), expression.plan()); }

    Evaluators prepare_distance(NumericalView<DistanceTag> expression, ConstructorView<RoleTag>, GraphBuilder<Kind>& graph)
    { return RoleEdgeDistanceEvaluator<Kind>(expression, graph, m_dependencies); }

    /// Query edges can range over pair vertices; maintaining them would materialize every edge.
    Evaluators prepare_distance(NumericalView<DistanceTag> expression, QueryView<> edges, GraphBuilder<Kind>& graph)
    { return QueryEdgeDistanceEvaluator<Kind>(expression, edges, graph, m_dependencies); }

    /// A state atom's evaluator: a Boolean one with its polarity, a concept or role one without.
    template<tyr::formalism::FactKind Fact, typename View>
    static AtomicEvaluator<Kind, Category, Fact> atomic(View expression)
    {
        if constexpr (std::same_as<Category, BooleanTag>)
            return AtomicEvaluator<Kind, Category, Fact>(expression.predicate(), expression.polarity());
        else
            return AtomicEvaluator<Kind, Category, Fact>(expression.predicate());
    }

    template<template<typename, typename> typename Expression, typename Tag, typename C>
    Evaluators prepare(urd::index_view<Expression<SemanticFamily, Tag>, C> expression, GraphBuilder<Kind>& graph)
    {
        if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::FluentTag>>)
            return atomic<tyr::formalism::FluentTag>(expression);
        else if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::DerivedTag>>)
            return atomic<tyr::formalism::DerivedTag>(expression);
        else if constexpr (std::same_as<Tag, RegisterTag>)
            return RegisterEvaluator<Kind, Category>(expression.slot().identifier());
        else if constexpr (std::same_as<Tag, ArgumentTag<Category>>)
            return ArgumentEvaluator<Kind, Category>(expression.argument().identifier());
        else if constexpr (std::same_as<Tag, DistanceTag>)
            return std::visit([&](auto edges) { return prepare_distance(expression, edges, graph); }, expression.edges());
        else if constexpr (std::same_as<Tag, ValueTag>)
            return ValueEvaluator<Kind>(graph.prepare(expression.operand(), m_dependencies));
        else if constexpr (std::same_as<Tag, CountTag>)
            return std::visit([&](auto child) -> Evaluators { return CountEvaluator<Kind>(graph.prepare(child, m_dependencies)); }, expression.operand());
        else if constexpr (std::same_as<Tag, NonemptyTag>)
            return std::visit([&](auto child) -> Evaluators { return NonemptyEvaluator<Kind>(graph.prepare(child, m_dependencies)); }, expression.operand());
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
        else if constexpr (NumericalBinaryTag<Tag>)
            return ScalarBinaryEvaluator<Kind, Category, Tag, NumericalTag>(graph.prepare(expression.left_operand(), m_dependencies),
                                                                            graph.prepare(expression.right_operand(), m_dependencies));
        else if constexpr (LogicalBinaryTag<Tag>)
            return ScalarBinaryEvaluator<Kind, Category, Tag, BooleanTag>(graph.prepare(expression.left_operand(), m_dependencies),
                                                                          graph.prepare(expression.right_operand(), m_dependencies));
        else if constexpr (ComparisonTag<Tag>)
            return ScalarBinaryEvaluator<Kind, Category, Tag, comparison_operand_t<Tag>>(graph.prepare(expression.left_operand(), m_dependencies),
                                                                                         graph.prepare(expression.right_operand(), m_dependencies));
        else if constexpr (std::same_as<Tag, NotTag>)
            return LogicalNotEvaluator<Kind>(graph.prepare(expression.operand(), m_dependencies));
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
void FeatureNode<Kind, Category>::update(EvaluationGraph<Kind>& graph, const Delta& delta, runir::kr::relational::Workspace& workspace)
{
    std::visit(
        [&](auto& evaluator)
        {
            evaluator.value.clear_delta();
            evaluator.update(graph, delta, workspace);
        },
        m_evaluator);
}

}  // namespace runir::kr::dl::semantics::incremental::detail

namespace runir::kr::dl::semantics::incremental::detail
{

/// One prepared query constructor. Operands identify preceding graph nodes;
/// each operation owns its result and reports only the last update's changes.
template<tyr::TaskKind Kind>
class QueryNode
{
public:
    QueryNode(QueryView<> expression, GraphBuilder<Kind>& graph);

    /// A concept or role lifted into a relation with the given columns; it has no query expression.
    template<ConceptOrRoleTag Category>
    QueryNode(ygg::FreeScratchRelations& scratch, EvaluationIndex<Category> argument, std::span<const ygg::ColumnLayout> columns) :
        m_dependencies { ygg::uint_t(argument.value) },
        m_operation(QueryFromDenotationEvaluator<Kind, Category>(scratch, argument, columns))
    {
    }

    /// A Datalog program, which its q_head nodes read; it has no query expression.
    QueryNode(DatalogProgramView program, GraphBuilder<Kind>& graph) : m_operation(QueryProgramEvaluator<Kind>(program, graph, m_dependencies)) {}

    /// The operation of a program node, if this is one.
    [[nodiscard]] const QueryProgramEvaluator<Kind>* program() const noexcept { return std::get_if<QueryProgramEvaluator<Kind>>(&m_operation); }

    [[nodiscard]] std::optional<QueryView<>> get_expression() const noexcept { return m_expression; }

    /// Whether this node lifts argument into a relation with exactly these columns.
    template<ConceptOrRoleTag Category>
    [[nodiscard]] bool lifts(EvaluationIndex<Category> argument, std::span<const ygg::ColumnLayout> columns) const
    {
        const auto* lifted = std::get_if<QueryFromDenotationEvaluator<Kind, Category>>(&m_operation);
        return !m_expression && lifted && lifted->argument == argument && std::ranges::equal(lifted->m_result->view().columns(), columns);
    }

    template<StateEvaluationContextConcept<Kind> Context>
    void initialize(EvaluationGraph<Kind>& graph, Context& context);
    void update(EvaluationGraph<Kind>& graph, const Delta& delta, runir::kr::relational::Workspace& workspace);

    [[nodiscard]] std::span<const ygg::uint_t> get_dependencies() const noexcept { return m_dependencies; }

    [[nodiscard]] ygg::FreeRelationBuilderView result() const;
    [[nodiscard]] const runir::kr::relational::incremental::Delta& delta() const;

private:
    using Operation = std::variant<QueryStaticEvaluator<Kind>,
                                   QueryAtomicEvaluator<Kind, tyr::formalism::FluentTag>,
                                   QueryAtomicEvaluator<Kind, tyr::formalism::DerivedTag>,
                                   QueryProjectionEvaluator<Kind>,
                                   QueryJoinEvaluator<Kind>,
                                   QueryGenericJoinEvaluator<Kind>,
                                   QueryFromDenotationEvaluator<Kind, ConceptTag>,
                                   QueryFromDenotationEvaluator<Kind, RoleTag>,
                                   QuerySetCombinationEvaluator<Kind, QueryUnionTag>,
                                   QuerySetCombinationEvaluator<Kind, QueryDifferenceTag>,
                                   QuerySelectionEvaluator<Kind, QueryRenameTag>,
                                   QuerySelectionEvaluator<Kind, QuerySelectEqualTag>,
                                   QuerySelectionEvaluator<Kind, QuerySelectValueTag>,
                                   QueryFromScalarEvaluator<Kind, BooleanTag>,
                                   QueryFromScalarEvaluator<Kind, NumericalTag>,
                                   QueryProgramEvaluator<Kind>,
                                   QueryHeadEvaluator<Kind>>;

    std::optional<QueryView<>> m_expression;
    urd::Store<urd::sequence<ygg::uint_t>> m_dependencies;
    Operation m_operation;
    Operation prepare_operation(QueryView<> expression, GraphBuilder<Kind>& graph);
};

template<tyr::TaskKind Kind>
QueryNode<Kind>::QueryNode(QueryView<> expression, GraphBuilder<Kind>& graph) : m_expression(expression), m_operation(prepare_operation(expression, graph))
{
}

template<tyr::TaskKind Kind>
template<StateEvaluationContextConcept<Kind> Context>
void QueryNode<Kind>::initialize(EvaluationGraph<Kind>& graph, Context& context)
{
    std::visit([&](auto& operation) { operation.initialize(graph, context); }, m_operation);
}

template<tyr::TaskKind Kind>
void QueryNode<Kind>::update(EvaluationGraph<Kind>& graph, const Delta& delta, runir::kr::relational::Workspace& workspace)
{
    std::visit([&](auto& operation) { operation.update(graph, delta, workspace); }, m_operation);
}

template<tyr::TaskKind Kind>
ygg::FreeRelationBuilderView QueryNode<Kind>::result() const
{
    return std::visit([](const auto& operation) -> ygg::FreeRelationBuilderView { return operation.result(); }, m_operation);
}

template<tyr::TaskKind Kind>
const runir::kr::relational::incremental::Delta& QueryNode<Kind>::delta() const
{
    return std::visit([](const auto& operation) -> const auto& { return operation.delta(); }, m_operation);
}

template<tyr::TaskKind Kind>
auto QueryNode<Kind>::prepare_operation(QueryView<> expression, GraphBuilder<Kind>& graph) -> Operation
{
    auto& scratch = graph.scratch();
    if (expression.is_static())
        return QueryStaticEvaluator<Kind>(scratch, expression);
    return std::visit(
        [&]<typename Tag>(QueryView<Tag> concrete) -> Operation
        {
            if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::FluentTag>>)
                return QueryAtomicEvaluator<Kind, tyr::formalism::FluentTag>(scratch, concrete);
            else if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::DerivedTag>>)
                return QueryAtomicEvaluator<Kind, tyr::formalism::DerivedTag>(scratch, concrete);
            else if constexpr (std::same_as<Tag, QueryProjectTag>)
                return QueryProjectionEvaluator<Kind>(scratch, graph.prepare(concrete.operand(), m_dependencies), concrete.plan());
            else if constexpr (std::same_as<Tag, QueryJoinTag>)
                return QueryJoinEvaluator<Kind>(scratch,
                                                graph.prepare(concrete.left_operand(), m_dependencies),
                                                graph.prepare(concrete.right_operand(), m_dependencies),
                                                concrete.plan());
            else if constexpr (std::same_as<Tag, QueryGenericJoinTag>)
            {
                auto args = urd::Store<urd::sequence<QueryEvaluationIndex>> {};
                for (const auto arg : concrete.args())
                    args.push_back(graph.prepare(arg, m_dependencies));
                return QueryGenericJoinEvaluator<Kind>(scratch, std::move(args), concrete.plan());
            }
            else if constexpr (std::same_as<Tag, QueryConceptTag>)
                return QueryFromDenotationEvaluator<Kind, ConceptTag>(scratch, graph.prepare(concrete.operand(), m_dependencies), concrete.schema());
            else if constexpr (std::same_as<Tag, QueryRoleTag>)
                return QueryFromDenotationEvaluator<Kind, RoleTag>(scratch, graph.prepare(concrete.operand(), m_dependencies), concrete.schema());
            else if constexpr (std::same_as<Tag, QueryUnionTag> || std::same_as<Tag, QueryDifferenceTag>)
                return QuerySetCombinationEvaluator<Kind, Tag>(scratch,
                                                               graph.prepare(concrete.left_operand(), m_dependencies),
                                                               graph.prepare(concrete.right_operand(), m_dependencies),
                                                               concrete.schema());
            else if constexpr (std::same_as<Tag, QueryRenameTag> || std::same_as<Tag, QuerySelectEqualTag> || std::same_as<Tag, QuerySelectValueTag>)
                return QuerySelectionEvaluator<Kind, Tag>(scratch, graph.prepare(concrete.operand(), m_dependencies), concrete);
            else if constexpr (std::same_as<Tag, QueryBooleanTag>)
                return QueryFromScalarEvaluator<Kind, BooleanTag>(scratch, graph.prepare(concrete.operand(), m_dependencies), concrete.schema());
            else if constexpr (std::same_as<Tag, QueryNumericalTag>)
                return QueryFromScalarEvaluator<Kind, NumericalTag>(scratch, graph.prepare(concrete.operand(), m_dependencies), concrete.schema());
            else if constexpr (std::same_as<Tag, QueryHeadTag>)
                return QueryHeadEvaluator<Kind>(scratch, concrete, graph, m_dependencies);
            else
                throw std::logic_error("Incremental query: a static constructor was marked dynamic.");
        },
        expression.variant());
}

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
