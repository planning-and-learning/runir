// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_REPOSITORY_IMPL_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_REPOSITORY_IMPL_HPP_

// How the repository prepares a feature for inserting it (prepare_for_insert): seen only by the source that
// instantiates the repository's inserts and finds (src/kr/features/syntax/repository.cpp), which includes every
// language's feature view (is_static of a concrete feature).

#include "runir/kr/features/syntax/feature_data.hpp"
#include "runir/kr/features/syntax/repository.hpp"

#include <variant>

namespace runir::kr::features
{

/// A feature's staticness, from its concrete feature (its language's is_static, its inputs as their bound features,
/// interned before it).
template<FeatureTag Category>
void prepare_for_insert(const Repository& repository, urd::data<Feature<Category>>& data)
{
    data.is_static = std::visit([&](auto index) { return is_static(repository.view(index)); }, data.variant);
}

}  // namespace runir::kr::features

#endif
