// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_LANGUAGES_HPP_
#define RUNIR_KR_FEATURES_LANGUAGES_HPP_

#include "runir/kr/arithmetic/outputs/declarations.hpp"
#include "runir/kr/datalog/outputs/declarations.hpp"
#include "runir/kr/description_logic/outputs/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/indexicals/outputs/declarations.hpp"
#include "runir/kr/measures/outputs/declarations.hpp"
#include "runir/kr/propositional/outputs/declarations.hpp"
#include "runir/kr/relational/outputs/declarations.hpp"

#include <boost/mp11.hpp>
#include <cstddef>

/// The feature languages, assembled: what a feature can be depends on every language, so this header, above
/// the languages' outputs, names them all.
namespace runir::kr::features
{

/// The indexical feature language (indexicals/outputs/): registers and call arguments (ConcreteFeature<Category>),
/// whose values the execution state supplies, of every feature category.
struct IndexicalTag
{
    static constexpr auto name = "Indexical";
    static constexpr auto section = "expression";  ///< Its features are written (:expression e).

    using Categories = FeatureCategories;

    /// Its features refer to a module's registers and call arguments, which the indexicals repository holds.
    using Records = boost::mp11::mp_list<>;

    template<typename Category>
    using ConcreteFeature = runir::kr::indexicals::outputs::ConcreteFeature<Category>;

    template<typename Kind, typename Mode>
    using Evaluation = runir::kr::indexicals::outputs::Evaluation<Kind, Mode>;
};

/// The description-logic feature language (description_logic/outputs/): its concrete features (ConcreteFeature<Category>), of every
/// category, and their evaluation over states (Evaluation<Kind, Mode>).
struct DescriptionLogicTag
{
    static constexpr auto name = "DescriptionLogic";
    static constexpr auto section = "expression";  ///< Its features are written (:expression e).

    using Categories = runir::kr::description_logic::outputs::Categories;

    /// Its features refer to DL constructors, which the DL repository holds.
    using Records = boost::mp11::mp_list<>;

    template<typename Category>
    using ConcreteFeature = runir::kr::description_logic::outputs::ConcreteFeature<Category>;

    template<typename Kind, typename Mode>
    using Evaluation = runir::kr::description_logic::outputs::Evaluation<Kind, Mode>;
};

/// The relational feature language (relational/outputs/): queries over the state's atoms and other features
/// (ConcreteFeature<Category>, relations and numericals).
struct RelationalTag
{
    static constexpr auto name = "Relational";
    static constexpr auto section = "expression";  ///< Its features are written (:expression e).
    using Categories = runir::kr::relational::outputs::Categories;
    using Records = runir::kr::relational::outputs::RecordTypes;
    template<typename Category>
    using ConcreteFeature = runir::kr::relational::outputs::ConcreteFeature<Category>;
    template<typename Kind, typename Mode>
    using Evaluation = runir::kr::relational::outputs::Evaluation<Kind, Mode>;
};

/// The Datalog feature language (datalog/outputs/): heads of a module's program (ConcreteFeature<Category>), whose
/// input slots read relation features of the other languages.
struct DatalogTag
{
    static constexpr auto name = "Datalog";
    static constexpr auto section = "head";  ///< Its features are written (:head h).

    using Categories = FeatureCategories;

    /// The records its features refer to: their programs.
    using Records = runir::kr::datalog::outputs::RecordTypes;

    template<typename Category>
    using ConcreteFeature = runir::kr::datalog::outputs::ConcreteFeature<Category>;

    template<typename Kind, typename Mode>
    using Evaluation = runir::kr::datalog::outputs::Evaluation<Kind, Mode>;
};

/// The measure feature language (measures/outputs/): b_nonempty and n_count of a relation feature of any language
/// (ConcreteFeature<Category>, Boolean and numerical).
struct MeasureTag
{
    static constexpr auto name = "Measure";
    static constexpr auto section = "expression";  ///< Its features are written (:expression e).

    using Categories = runir::kr::measures::outputs::Categories;

    using Records = runir::kr::measures::outputs::RecordTypes;

    template<typename Category>
    using ConcreteFeature = runir::kr::measures::outputs::ConcreteFeature<Category>;

    template<typename Kind, typename Mode>
    using Evaluation = runir::kr::measures::outputs::Evaluation<Kind, Mode>;
};

/// The arithmetic feature language (arithmetic/outputs/): constants, operations and comparisons of numerical features
/// (ConcreteFeature<Category>, Boolean and numerical).
struct ArithmeticTag
{
    static constexpr auto name = "Arithmetic";
    static constexpr auto section = "expression";  ///< Its features are written (:expression e).

    using Categories = runir::kr::arithmetic::outputs::Categories;

    using Records = runir::kr::arithmetic::outputs::RecordTypes;

    template<typename Category>
    using ConcreteFeature = runir::kr::arithmetic::outputs::ConcreteFeature<Category>;

    template<typename Kind, typename Mode>
    using Evaluation = runir::kr::arithmetic::outputs::Evaluation<Kind, Mode>;
};

/// The propositional feature language (propositional/outputs/): nullary atoms of the state and the goal, constants,
/// negation, connectives and comparisons of Boolean features (ConcreteFeature<Category>, Boolean).
struct PropositionalTag
{
    static constexpr auto name = "Propositional";
    static constexpr auto section = "expression";  ///< Its features are written (:expression e).

    using Categories = runir::kr::propositional::outputs::Categories;

    using Records = runir::kr::propositional::outputs::RecordTypes;

    template<typename Category>
    using ConcreteFeature = runir::kr::propositional::outputs::ConcreteFeature<Category>;

    template<typename Kind, typename Mode>
    using Evaluation = runir::kr::propositional::outputs::Evaluation<Kind, Mode>;
};

/// The feature languages, in the order a state's features are evaluated: a language's features may read (through
/// inputs) features of the languages before it in the same stratum, and of any language in the strata below.
using FeatureLanguages =
    boost::mp11::mp_list<IndexicalTag, DescriptionLogicTag, RelationalTag, DatalogTag, MeasureTag, ArithmeticTag, PropositionalTag>;

/// The concrete feature of Category in each feature language.
template<typename Category>
struct ConcreteFeatureOf
{
    template<typename Language>
    using fn = typename Language::template ConcreteFeature<Category>;
};

/// Whether Language produces features of Category.
template<typename Category>
struct ProducesCategory
{
    template<typename Language>
    using fn = boost::mp11::mp_contains<typename Language::Categories, Category>;
};

/// The concrete features of FeatureTag, one per feature language that produces it: a feature's alternatives.
template<typename FeatureTag>
using ConcreteFeatureTypes = boost::mp11::mp_transform_q<ConcreteFeatureOf<FeatureTag>, boost::mp11::mp_filter_q<ProducesCategory<FeatureTag>, FeatureLanguages>>;

/// The concrete features of a feature language, one per category it produces.
template<typename Language>
using LanguageFeatureTypes = boost::mp11::mp_transform<Language::template ConcreteFeature, typename Language::Categories>;

/// The features of every category, then the concrete features of every language.
/// Whether Record is a concrete feature of Language.
template<typename Language, typename Record>
using IsConcreteFeatureOf = boost::mp11::mp_contains<LanguageFeatureTypes<Language>, Record>;

/// The position in FeatureLanguages of the language whose concrete feature Record is.
template<typename Record>
inline constexpr std::size_t language_position = boost::mp11::mp_find_if_q<FeatureLanguages, boost::mp11::mp_bind_back<IsConcreteFeatureOf, Record>>::value;

/// The language whose concrete feature Record is.
template<typename Record>
using LanguageOf = boost::mp11::mp_at_c<FeatureLanguages, language_position<Record>>;

/// The records a feature language owns besides its concrete features.
template<typename Language>
using LanguageRecordTypes = typename Language::Records;

using FeatureTypes = boost::mp11::mp_append<boost::mp11::mp_transform<Feature, FeatureCategories>,
                                            boost::mp11::mp_apply<boost::mp11::mp_append, boost::mp11::mp_transform<LanguageFeatureTypes, FeatureLanguages>>,
                                            boost::mp11::mp_apply<boost::mp11::mp_append, boost::mp11::mp_transform<LanguageRecordTypes, FeatureLanguages>>>;

/// The features repository's records.
using RepositoryTypes = FeatureTypes;

}  // namespace runir::kr::features

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/features/syntax/repository.cpp (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::features::Repository>
{
    using kinds = runir::kr::features::RepositoryTypes;
};

#endif
