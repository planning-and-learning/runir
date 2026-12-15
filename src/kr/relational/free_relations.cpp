// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The repository of free relations. Compiled on its own, outside the unity batches (src/kr/CMakeLists.txt).

#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/repository_impl.hpp>
#include <yggdrasil/formalism/repository_instantiations.hpp>

// The repository of free relations (yggdrasil/formalism/free_relations.hpp), which the relational component holds: yggdrasil has no
// library of its own to instantiate it in.
YGG_FORMALISM_REPOSITORY(, ygg::FreeRelationRepository, 2, 1)
