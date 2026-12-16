// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository_instantiations.hpp"

#include <cassert>
#include <memory>
#include <runir/kr/relational/syntax/repository.hpp>
#include <utility>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_impl.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/part_instantiations.hpp>
#include <yggdrasil/formalism/symbol_repository.hpp>

namespace runir::kr::description_logic::semantics
{

/// Its stores: its symbols, and the pools of its concept and role denotations.
struct DenotationRepository::Impl
{
    Symbols symbols;
    DenotationPool<ConceptTag> concepts;
    DenotationPool<RoleTag> roles;
};

DenotationRepository::DenotationRepository(std::shared_ptr<const tyr::formalism::Repository> formalism_repository) :
    NestsBase(std::move(formalism_repository)),
    m_impl(std::make_unique<Impl>()),
    m_relation_repository(),
    m_index(ygg::next_layer())
{ this->reset(); }

DenotationRepository::~DenotationRepository() = default;

void DenotationRepository::reset() noexcept
{
    m_impl->symbols.clear();
    m_impl->concepts.clear();
    m_impl->roles.clear();
    m_relation_repository.clear();
}

auto DenotationRepository::own_parts() const -> OwnParts<false>
{ return { { *this, m_impl->symbols }, { *this, m_impl->concepts }, { *this, m_impl->roles } }; }

auto DenotationRepository::own_parts() -> OwnParts<true> { return { { *this, m_impl->symbols }, { *this, m_impl->concepts }, { *this, m_impl->roles } }; }

}  // namespace runir::kr::description_logic::semantics

// The parts and builders of the library's repositories, which its other sources only declare.
YGG_FORMALISM_PART(, runir::kr::description_logic::semantics::DenotationRepository, 0, 4)
YGG_FORMALISM_PART(, runir::kr::description_logic::semantics::DenotationRepository, 1, 1)
YGG_FORMALISM_PART(, runir::kr::description_logic::semantics::DenotationRepository, 2, 1)
YGG_FORMALISM_BUILDER(, runir::kr::description_logic::semantics::RecordStorage, 6)
YGG_FORMALISM_BUILDER(, runir::kr::description_logic::semantics::RelationStorage, 4)
YGG_FORMALISM_INTERNING(, runir::kr::description_logic::semantics::RecordStorage, 0, 6)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::description_logic::semantics::RecordStorage, 0, 6)
YGG_FORMALISM_INTERNING(, runir::kr::description_logic::semantics::RelationStorage, 0, 4)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::description_logic::semantics::RelationStorage, 0, 4)
