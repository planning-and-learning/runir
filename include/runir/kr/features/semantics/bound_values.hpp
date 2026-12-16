// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_BOUND_VALUES_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_BOUND_VALUES_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/declarations.hpp"

#include <boost/mp11.hpp>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::features
{

/// A feature of a category, as the languages read the features bound to their inputs.
template<FeatureTag Category>
using BoundFeatureView = urd::index_view<Feature<Category>, runir::kr::features::Repository>;

/// A feature bound to an input, evaluated in a state: its value and its change into the state (none where its language
/// knows no exact change).
template<FeatureTag Category>
struct BoundValue
{
    urd::index<Feature<Category>> feature;
    Value<Category> value;
    std::optional<Change<Category>> change;
};

/// The features bound to a language's inputs, evaluated in a state before the language reads them (bind_inputs): the
/// driver (features::evaluate, ModuleEvaluation) evaluates them, so a language never calls back into the others.
template<typename Categories = FeatureCategories>
class BoundValuesOf;

template<typename... Categories>
class BoundValuesOf<boost::mp11::mp_list<Categories...>>
{
    std::tuple<urd::Store<urd::sequence<BoundValue<Categories>>>...> m_values;

    template<FeatureTag Category>
    const BoundValue<Category>& find(BoundFeatureView<Category> feature) const
    {
        // ponytail: a linear scan; a feature binds few inputs.
        for (const auto& bound : std::get<urd::Store<urd::sequence<BoundValue<Category>>>>(m_values))
            if (bound.feature == feature.index())
                return bound;
        throw std::logic_error("BoundValues: an input's bound feature was not evaluated before its language reads it.");
    }

public:
    template<FeatureTag Category>
    void assign(BoundFeatureView<Category> feature, Value<Category> value, std::optional<Change<Category>> change)
    { std::get<urd::Store<urd::sequence<BoundValue<Category>>>>(m_values).push_back(BoundValue<Category> { feature.index(), value, change }); }

    template<FeatureTag Category>
    [[nodiscard]] const Value<Category>& value(BoundFeatureView<Category> feature) const
    { return find(feature).value; }

    template<FeatureTag Category>
    [[nodiscard]] const std::optional<Change<Category>>& change(BoundFeatureView<Category> feature) const
    { return find(feature).change; }
};

using BoundValues = BoundValuesOf<>;

}  // namespace runir::kr::features

#endif
