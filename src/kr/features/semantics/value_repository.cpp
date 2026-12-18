// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/semantics/value_repository.hpp"

#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_impl.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>

// The builders of the value repository (free relations: their schemas, columns, rows and relations), which its other
// sources only declare.
YGG_FORMALISM_BUILDER(, runir::kr::features::ValueRelationStorage, 4)
YGG_FORMALISM_INTERNING(, runir::kr::features::ValueRelationStorage, 0, 4)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::features::ValueRelationStorage, 0, 4)
