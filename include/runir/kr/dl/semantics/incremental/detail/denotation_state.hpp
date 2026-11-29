// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_DENOTATION_STATE_HPP_
#define RUNIR_KR_DL_SEMANTICS_INCREMENTAL_DETAIL_DENOTATION_STATE_HPP_

#include "runir/kr/dl/semantics/incremental/denotation_delta.hpp"
#include "runir/kr/dl/semantics/interning.hpp"

#include <urd/bits.hpp>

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

    [[nodiscard]] const auto& get_builder() const noexcept { return m_result; }

    [[nodiscard]] const auto& get_delta() const noexcept { return m_delta; }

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

    [[nodiscard]] DenotationBuilderView<Category> get_result(const DenotationRepository& repository) const noexcept
    { return urd::resolve(m_result, repository); }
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

    [[nodiscard]] const auto& get_builder() const noexcept { return m_result; }

    [[nodiscard]] auto get_value() const noexcept { return m_result.value; }

    [[nodiscard]] bool changed() const noexcept { return m_changed; }

    void assign(DenotationView<Category> source, RecordStorage&, const DenotationRepository&) { initialize(source.value()); }

    void assign(DenotationBuilderView<Category> source, RecordStorage&, const DenotationRepository&) { initialize(source.value()); }

    void set(DenotationElementView<Category> value) noexcept
    {
        m_changed = m_result.get() != value;
        m_result.get() = value;
    }

    [[nodiscard]] DenotationBuilderView<Category> get_result(const DenotationRepository& repository) const noexcept
    { return urd::resolve(m_result, repository); }
};

}  // namespace runir::kr::dl::semantics::incremental::detail

#endif
