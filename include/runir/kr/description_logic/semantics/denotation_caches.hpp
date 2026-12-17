// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_DENOTATION_CACHES_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_DENOTATION_CACHES_HPP_

#include "runir/kr/description_logic/syntax/repository.hpp"
#include <urd/elements/handle.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/scratch_relation.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::description_logic::semantics
{

/// Memoization for a fixed task and constructor repository factory. It owns the denotations it caches: scratch relations
/// it draws (scratch()), not interned (evaluation interns nothing; a caller interns what must outlive it). Reset
/// dynamic entries before changing state, registers, or arguments: that frees their relations and invalidates their
/// views. Reset all entries before changing the repository factory.
///
/// The maps sit behind a pointer: src/kr/description_logic/semantics/denotation_caches.cpp defines them and the members, for each
/// category, so that no other source completes a map (brokkr's template rules, rule 6).
class DenotationCaches
{
public:
    /// The maps: defined in denotation_caches.cpp.
    struct Impl;

    DenotationCaches();
    DenotationCaches(const DenotationCaches&) = delete;
    DenotationCaches& operator=(const DenotationCaches&) = delete;
    DenotationCaches(DenotationCaches&&) noexcept;
    DenotationCaches& operator=(DenotationCaches&&) noexcept;
    ~DenotationCaches();

    /// The cached denotation of the constructor in the static or the dynamic partition, if any.
    template<CategoryTag Category>
    [[nodiscard]] std::optional<ygg::FreeRelationBuilderView> find(bool is_static, ConstructorView<Category> constructor) const;
    /// Caches the denotation of the constructor (a relation drawn from scratch()); an entry already there is kept and
    /// returned.
    template<CategoryTag Category>
    ygg::FreeRelationBuilderView insert(bool is_static, ConstructorView<Category> constructor, urd::handle<ygg::FreeScratchRelation> denotation);
    template<CategoryTag Category>
    void erase(bool is_static, ConstructorView<Category> constructor);
    /// The number of cached denotations of the category in a partition.
    template<CategoryTag Category>
    [[nodiscard]] std::size_t size(bool is_static) const;

    /// The scratch relations its denotations are drawn from.
    [[nodiscard]] ygg::FreeScratchRelations& scratch() noexcept;

    void reset_dynamic() noexcept;
    void reset_all() noexcept;

private:
    std::unique_ptr<Impl> m_impl;
};

}  // namespace runir::kr::description_logic::semantics

#endif
