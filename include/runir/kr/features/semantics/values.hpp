// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_VALUES_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_VALUES_HPP_

#include "runir/kr/features/declarations.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <limits>
#include <ranges>
#include <variant>
#include <yggdrasil/core/config.hpp>
#include <yggdrasil/formalism/canonicalization.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/relation_builder.hpp>
#include <yggdrasil/formalism/relation_view.hpp>
#include <yggdrasil/formalism/relation_view_concepts.hpp>
#include <yggdrasil/formalism/repository.hpp>

namespace runir::kr::features
{

/// The value a feature of a category evaluates to: a Boolean's a bool, a numerical's a number.
template<FeatureTag Category>
struct ValueOf;

template<>
struct ValueOf<BooleanTag>
{
    using type = bool;
};

template<>
struct ValueOf<NumericalTag>
{
    using type = ygg::uint_t;
};

/// A set of object tuples: a relation, interned or being built (a DL concept's or role's denotation, a query's or a
/// Datalog head's rows, a register's tuple).
template<>
struct ValueOf<RelationTag>
{
    using type = std::variant<ygg::FreeRelationView, ygg::FreeRelationBuilderView>;
};

template<FeatureTag Category>
using Value = typename ValueOf<Category>::type;

/// Calls `f(values)` with each tuple of a set of object tuples (its objects' values, a range of ygg::Value, in order)
/// until `f` returns false; whether every call returned true.
template<typename F>
bool for_each_tuple(const Value<RelationTag>& value, F f)
{
    return std::visit(
        [&](const auto& form) -> bool
        {
            for (const auto row : form.rows())
                if (!ygg::with_values(row, [&](const auto& values) -> bool { return f(values); }))
                    return false;
            return true;
        },
        value);
}

/// Whether a set of object tuples has no tuple.
inline bool empty(const Value<RelationTag>& value)
{
    return for_each_tuple(value, [](const auto&) { return false; });
}

/// The least value in column `column` of a set of tuples, the largest uint_t (infinity) if it has no tuple.
inline ygg::uint_t least_value(const Value<RelationTag>& value, std::size_t column)
{
    auto result = std::numeric_limits<ygg::uint_t>::max();
    for_each_tuple(value,
                   [&](const auto& values)
                   {
                       result = std::min(result, ygg::decode_value<ygg::uint_t>(*std::ranges::next(std::ranges::begin(values), column)));
                       return true;
                   });
    return result;
}

/// Whether a set of object tuples contains the tuple of `values` (a range of ygg::Value; a tuple of another arity is in
/// none).
template<typename Values>
bool contains_tuple(const Value<RelationTag>& value, const Values& values)
{
    return std::visit([&](const auto& form) { return form.contains(values); }, value);
}

}  // namespace runir::kr::features

#endif
