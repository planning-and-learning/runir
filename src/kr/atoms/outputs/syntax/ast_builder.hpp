// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_ATOMS_OUTPUTS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_ATOMS_OUTPUTS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_builder.hpp"
#include "kr/features/syntax/ast_context.hpp"
#include "runir/kr/atoms/outputs/syntax/feature_builder.hpp"
#include "runir/kr/atoms/syntax/repository.hpp"

#include <tyr/formalism/declarations.hpp>
#include <urd/elements/assign.hpp>

/// Builds atoms features: the atoms of a predicate in the state or the goal, read by other languages as inputs.
namespace runir::kr::atoms::outputs
{

using FeatureView = runir::kr::features::FeatureView<runir::kr::features::RelationTag>;

/// The anonymous atoms feature of `atom`, a record of the atoms repository.
template<typename Tag>
FeatureView intern_feature(AtomView<Tag> atom, runir::kr::features::Repository& repository, runir::kr::features::Builder& builder)
{
    auto data = runir::kr::features::checkout<ConcreteFeature<runir::kr::features::RelationTag>>(builder);
    urd::assign(data->expression, atom);
    return runir::kr::features::intern_concrete_feature<runir::kr::features::RelationTag>(repository.insert(*data, builder).first, "", repository, builder);
}

/// The anonymous atoms feature of a predicate's atoms in the state.
template<tyr::formalism::FactKind T>
FeatureView intern_state_feature(tyr::formalism::PredicateView<T> predicate, runir::kr::features::Repository& repository, runir::kr::features::LanguageBuilders& builders)
{
    auto& atoms = repository.get<Repository>();
    auto data = checkout<Atom<AtomicStateTag<T>>>(builders.atoms);
    urd::assign(data->predicate, predicate);
    return intern_feature(atoms.insert(*data, builders.atoms).first, repository, builders.features);
}

/// The anonymous atoms feature of a predicate's atoms in the goal, of a polarity.
template<tyr::formalism::FactKind T>
FeatureView
intern_goal_feature(tyr::formalism::PredicateView<T> predicate, bool polarity, runir::kr::features::Repository& repository, runir::kr::features::LanguageBuilders& builders)
{
    auto& atoms = repository.get<Repository>();
    auto data = checkout<Atom<AtomicGoalTag<T>>>(builders.atoms);
    urd::assign(data->predicate, predicate);
    data->polarity = polarity;
    return intern_feature(atoms.insert(*data, builders.atoms).first, repository, builders.features);
}

}  // namespace runir::kr::atoms::outputs

#endif
