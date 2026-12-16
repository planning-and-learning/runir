// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/kr/description_logic/serialization.hpp"

#include <runir/kr/description_logic/syntax/record_view.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>

namespace runir::kr::description_logic
{
void bind_concept_serialization()
{ ygg::python::bind_serialization(ygg::python::index_views<runir::kr::description_logic::Repository, runir::kr::description_logic::ConceptTypes> {}); }
}  // namespace runir::kr::description_logic
