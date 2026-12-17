// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"

#include <runir/kr/classifier/syntax/repository.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <yggdrasil/python/serialization.hpp>

namespace runir::kr::classifier
{
/// The classifiers' records.
void bind_serialization() { ygg::python::bind_serialization(ygg::python::index_views<Repository, RepositoryTypes> {}); }
}  // namespace runir::kr::classifier
