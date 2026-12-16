// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INTERNING_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_INTERNING_HPP_

#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"

#include <span>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::description_logic::semantics
{

/// `destination` holding `source` (a denotation or a builder's view of one): a concept's or role's words copied into
/// its own (its buffer kept; `storage` holds no words of it).
template<runir::kr::features::ValueCategoryTag Category, typename Source>
    requires DenotationViewConcept<Source, Category>
DenotationBuilder<Category>& assign(DenotationBuilder<Category>& destination, Source source, RecordStorage& /*storage*/)
{
    if constexpr (ConceptOrRoleTag<Category>)
    {
        const auto bits = source.values().bits();
        destination.num_objects = bits.num_objects();
        destination.values = bits;
    }
    else
        destination.value = source.value();
    destination.index = {};
    return destination;
}

}  // namespace runir::kr::description_logic::semantics

#endif
