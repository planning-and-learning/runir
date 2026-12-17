// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_CHANGES_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_CHANGES_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/incremental/delta.hpp"
#include "runir/kr/relational/semantics/incremental/delta.hpp"

#include <yggdrasil/formalism/canonicalization.hpp>

namespace runir::kr::features
{

/// The change of a feature's value between the state its language entered before and the current one, as the language
/// that produces the feature reports it (a reading language takes it instead of comparing the two values): a Boolean's
/// or a numerical's delta.
template<FeatureTag Category>
struct ChangeOf
{
    using type = incremental::Delta<Category>;
};

/// A set of object tuples: the producer's delta (rows added and removed), borrowed.
template<>
struct ChangeOf<RelationTag>
{
    using type = const incremental::Delta<RelationTag>*;
};

template<FeatureTag Category>
using Change = typename ChangeOf<Category>::type;

/// Calls `f(values, added)` with each tuple that a set of object tuples gained (`added`) or lost, its objects' values
/// (a range of ygg::Value) in order: the removed tuples first.
template<typename F>
void for_each_tuple_change(const Change<RelationTag>& change, F&& f)
{
    const auto [added, removed] = change->change();
    for (const auto row : removed.rows())
        ygg::with_values(row, [&](const auto& values) { f(values, false); });
    for (const auto row : added.rows())
        ygg::with_values(row, [&](const auto& values) { f(values, true); });
}

}  // namespace runir::kr::features

#endif
