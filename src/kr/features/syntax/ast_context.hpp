// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_FEATURES_SYNTAX_AST_CONTEXT_HPP_
#define RUNIR_SRC_KR_FEATURES_SYNTAX_AST_CONTEXT_HPP_

#include "runir/kr/arithmetic/syntax/repository.hpp"
#include "runir/kr/atoms/syntax/repository.hpp"
#include "runir/kr/datalog/syntax/repository.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/errors.hpp"
#include "runir/kr/features/syntax/ast/ast.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/indexicals/syntax/repository.hpp"
#include "runir/kr/measures/syntax/repository.hpp"
#include "runir/kr/propositional/syntax/repository.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <string>
#include <tyr/formalism/planning/declarations.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <variant>
#include <yggdrasil/diagnostics/x3.hpp>
#include <yggdrasil/formalism/builder.hpp>

/// What building one expression (one sentence) into features needs (ast_builder.hpp, and each language's
/// <language>/outputs/syntax/ast_builder.hpp).
namespace runir::kr::features
{

using FeatureReference = std::
    variant<urd::index<Feature<RelationTag>>, urd::index<Feature<runir::kr::features::BooleanTag>>, urd::index<Feature<runir::kr::features::NumericalTag>>>;

/// A declared register or argument: its name and its indexical feature.
template<FeatureTag Category>
struct Declaration
{
    std::string name;
    urd::index<Feature<Category>> feature;
};

template<FeatureTag Category>
using Declarations = urd::Store<urd::sequence<Declaration<Category>>>;

/// What the names in an expression refer to, built before the expression by whoever declares them: named features,
/// and registers and arguments in declaration order ((:register 0) by position, (:register r) by name).
struct Names
{
    urd::Store<urd::map<std::string, FeatureReference>> features;
    Declarations<RelationTag> registers;
    Declarations<RelationTag> relation_arguments;
    Declarations<runir::kr::features::BooleanTag> boolean_arguments;
    Declarations<runir::kr::features::NumericalTag> numerical_arguments;
};

/// The scratch builders of the features repository and of each language's, reused by every record a build interns.
struct LanguageBuilders
{
    Builder features;
    runir::kr::atoms::Builder atoms;
    runir::kr::indexicals::Builder indexicals;
    runir::kr::description_logic::Builder description_logic;
    runir::kr::relational::expression::Builder relational;
    runir::kr::propositional::Builder propositional;
    runir::kr::arithmetic::Builder arithmetic;
    runir::kr::measures::Builder measures;
    runir::kr::datalog::Builder datalog;
};

struct AstContext
{
    tyr::formalism::DomainView domain;
    // NOLINTBEGIN(cppcoreguidelines-avoid-const-or-ref-data-members): a parse's collaborators, made for one call, never stored.
    const ygg::diagnostics::DiagnosticContext& diagnostics;
    Repository& repository;
    const Names& names;
    LanguageBuilders& builders;
    // NOLINTEND(cppcoreguidelines-avoid-const-or-ref-data-members)
};

/// A record of a language repository, built by `fill` (its builder's members) in `builder`'s scratch.
template<typename Record, typename LanguageRepository, typename LanguageBuilder, typename Fill>
urd::index_view<Record, LanguageRepository> intern_record(LanguageRepository& repository, LanguageBuilder& builder, Fill fill)
{
    auto data = ygg::formalism::checkout<Record>(builder);
    fill(*data);
    return repository.insert(*data, builder).first;
}

}  // namespace runir::kr::features

#endif
