// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_ATOMS_OUTPUTS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_ATOMS_OUTPUTS_SYNTAX_AST_BUILDER_HPP_

#include "kr/features/syntax/ast_builder.hpp"
#include "kr/features/syntax/ast_context.hpp"
#include "kr/features/syntax/resolution.hpp"
#include "runir/kr/atoms/outputs/syntax/feature_builder.hpp"
#include "runir/kr/atoms/syntax/ast/ast.hpp"
#include "runir/kr/atoms/syntax/repository.hpp"

#include <boost/variant/apply_visitor.hpp>
#include <concepts>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/assign.hpp>

/// Builds atoms features: the atoms of a predicate in the state or the goal, read by other languages as inputs.
namespace runir::kr::atoms::outputs
{

using FeatureView = runir::kr::features::FeatureView<runir::kr::features::RelationTag>;

/// The anonymous atoms feature of `atom`: its concrete feature in the atoms repository, its feature in the features
/// repository.
template<typename Tag>
FeatureView intern_feature(AtomView<Tag> atom, runir::kr::features::Repository& repository, runir::kr::features::LanguageBuilders& builders)
{
    auto data = checkout<ConcreteFeature<runir::kr::features::RelationTag>>(builders.atoms);
    urd::assign(data->expression, atom);
    const auto concrete = repository.get<Repository>().insert(*data, builders.atoms).first;
    return runir::kr::features::intern_concrete_feature<runir::kr::features::RelationTag>(concrete, "", repository, builders.features);
}

/// The anonymous atoms feature of a predicate's atoms in the state.
template<tyr::formalism::FactKind T>
FeatureView intern_state_feature(tyr::formalism::PredicateView<T> predicate, runir::kr::features::Repository& repository, runir::kr::features::LanguageBuilders& builders)
{
    auto& atoms = repository.get<Repository>();
    auto data = checkout<Atom<AtomicStateTag<T>>>(builders.atoms);
    urd::assign(data->predicate, predicate);
    return intern_feature(atoms.insert(*data, builders.atoms).first, repository, builders);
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
    return intern_feature(atoms.insert(*data, builders.atoms).first, repository, builders);
}

/// The anonymous atoms feature of an atoms expression: (q_atomic_state "p"), (q_atomic_goal "p" true|false).
inline FeatureView build_feature(const ast::Atoms& node, const runir::kr::features::AstContext& context)
{
    return boost::apply_visitor(
        [&]<typename Node>(const Node& alternative) -> FeatureView
        {
            return runir::kr::features::resolve_predicate(context.domain,
                                                          alternative.predicate_name,
                                                          context.diagnostics,
                                                          [&]<typename T>(T, tyr::formalism::PredicateView<T> predicate)
                                                          {
                                                              if constexpr (std::same_as<Node, ast::AtomicState>)
                                                                  return intern_state_feature<T>(predicate, context.repository, context.builders);
                                                              else
                                                                  return intern_goal_feature<T>(predicate, alternative.polarity, context.repository, context.builders);
                                                          });
        },
        node.get());
}

}  // namespace runir::kr::atoms::outputs

#endif
