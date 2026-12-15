// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DECLARATIONS_HPP_
#define RUNIR_KR_FEATURES_DECLARATIONS_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/features/dl/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::features
{

/// The category of a query feature: a DL query has no DL category of its own.
struct QueryFeature
{
    static constexpr auto name = "Query";
    static constexpr auto keyword = "query";
};

/// The categories of features: the DL categories and the query category. They are semantic categories, the same in
/// every feature language.
template<typename T>
concept FeatureTag = std::same_as<T, runir::kr::dl::ConceptTag> || std::same_as<T, runir::kr::dl::RoleTag> || std::same_as<T, runir::kr::dl::BooleanTag>
                     || std::same_as<T, runir::kr::dl::NumericalTag> || std::same_as<T, QueryFeature>;

/// The feature categories a policy names features of.
using FeatureCategories =
    boost::mp11::mp_list<runir::kr::dl::ConceptTag, runir::kr::dl::RoleTag, runir::kr::dl::BooleanTag, runir::kr::dl::NumericalTag, QueryFeature>;

/// The description-logic feature language (features/dl/).
struct DescriptionLogicTag
{
    static constexpr auto name = "DescriptionLogic";

    template<typename Category>
    using ConcreteFeature = runir::kr::features::dl::ConcreteFeature<Category>;
};

/// The feature languages: a feature holds a concrete feature of one of them.
using FeatureLanguages = boost::mp11::mp_list<DescriptionLogicTag>;

/// A feature of FeatureTag: a concrete feature of any feature language.
template<typename FeatureTag>
struct Feature
{
    static constexpr std::string_view name = urd::joined_name<"Feature", FeatureTag::name>;
    using storage = urd::interned;
};

/// The concrete feature of Category in each feature language.
template<typename Category>
struct ConcreteFeatureOf
{
    template<typename Language>
    using fn = typename Language::template ConcreteFeature<Category>;
};

/// The concrete features of FeatureTag, one per feature language: a feature's alternatives.
template<typename FeatureTag>
using ConcreteFeatureTypes = boost::mp11::mp_transform_q<ConcreteFeatureOf<FeatureTag>, FeatureLanguages>;

/// The concrete features of a feature language, one per category.
template<typename Language>
using LanguageFeatureTypes = boost::mp11::mp_transform<Language::template ConcreteFeature, FeatureCategories>;

/// The features of every category, then the concrete features of every language.
using FeatureTypes = boost::mp11::mp_append<boost::mp11::mp_transform<Feature, FeatureCategories>,
                                            boost::mp11::mp_apply<boost::mp11::mp_append, boost::mp11::mp_transform<LanguageFeatureTypes, FeatureLanguages>>>;

}  // namespace runir::kr::features

#endif
