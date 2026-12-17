// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/denotation_caches.hpp"

#include <array>
#include <runir/kr/relational/semantics/relation_view.hpp>
#include <tuple>
#include <urd/repr/maps/std_map.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>

namespace runir::kr::description_logic::semantics
{

struct DenotationCaches::Impl
{
    template<CategoryTag Category>
    using Cache = urd::Store<urd::map<ConstructorView<Category>, urd::handle<ygg::FreeScratchRelation>>>;

    struct Partition
    {
        std::tuple<Cache<ConceptTag>, Cache<RoleTag>> values;

        void clear() noexcept
        {
            std::apply([](auto&... caches) { (caches.clear(), ...); }, values);
        }
    };

    template<CategoryTag Category>
    Cache<Category>& get(bool is_static) noexcept
    { return std::get<Cache<Category>>(partitions[is_static].values); }

    /// Declared first, so that the partitions' relations go back to it before it is destroyed.
    ygg::FreeScratchRelations scratch;
    std::array<Partition, 2> partitions;
};

DenotationCaches::DenotationCaches() : m_impl(std::make_unique<Impl>()) {}

DenotationCaches::DenotationCaches(DenotationCaches&&) noexcept = default;
DenotationCaches& DenotationCaches::operator=(DenotationCaches&&) noexcept = default;
DenotationCaches::~DenotationCaches() = default;

template<CategoryTag Category>
std::optional<ygg::FreeRelationBuilderView> DenotationCaches::find(bool is_static, ConstructorView<Category> constructor) const
{
    const auto& cache = m_impl->template get<Category>(is_static);
    if (const auto it = cache.find(constructor); it != cache.end())
        return it->second->view();
    return std::nullopt;
}

template<CategoryTag Category>
ygg::FreeRelationBuilderView DenotationCaches::insert(bool is_static, ConstructorView<Category> constructor, urd::handle<ygg::FreeScratchRelation> denotation)
{ return m_impl->template get<Category>(is_static).emplace(constructor, std::move(denotation)).first->second->view(); }

template<CategoryTag Category>
void DenotationCaches::erase(bool is_static, ConstructorView<Category> constructor)
{ m_impl->template get<Category>(is_static).erase(constructor); }

template<CategoryTag Category>
std::size_t DenotationCaches::size(bool is_static) const
{ return m_impl->template get<Category>(is_static).size(); }

ygg::FreeScratchRelations& DenotationCaches::scratch() noexcept { return m_impl->scratch; }

void DenotationCaches::reset_dynamic() noexcept { m_impl->partitions[false].clear(); }

void DenotationCaches::reset_all() noexcept
{
    reset_dynamic();
    m_impl->partitions[true].clear();
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage,bugprone-macro-parentheses): explicit instantiations, declarations, which no function gives
#define RUNIR_DENOTATION_CACHES(Category)                                                                                            \
    template std::optional<ygg::FreeRelationBuilderView> DenotationCaches::find<Category>(bool, ConstructorView<Category>) const; \
    template ygg::FreeRelationBuilderView DenotationCaches::insert<Category>(bool, ConstructorView<Category>, urd::handle<ygg::FreeScratchRelation>); \
    template void DenotationCaches::erase<Category>(bool, ConstructorView<Category>);                                                \
    template std::size_t DenotationCaches::size<Category>(bool) const;
// NOLINTEND(cppcoreguidelines-macro-usage,bugprone-macro-parentheses)

RUNIR_DENOTATION_CACHES(ConceptTag)
RUNIR_DENOTATION_CACHES(RoleTag)

}  // namespace runir::kr::description_logic::semantics
