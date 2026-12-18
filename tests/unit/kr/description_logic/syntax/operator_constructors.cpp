// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "runir/kr/features/syntax/repository.hpp"

#include <gtest/gtest.h>
#include <runir/kr/description_logic/semantics/syntactic_complexity.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/features/semantics/value_repository.hpp>
#include <runir/kr/relational/syntax/repository.hpp>
#include <tyr/formalism/planning/parser.hpp>

namespace runir::tests
{
namespace
{

auto wrap_concept(runir::kr::description_logic::Repository& repository, auto value)
{
    auto data = urd::data<runir::kr::description_logic::Constructor<runir::kr::description_logic::ConceptTag>>(value.index(), false);
    return repository.insert(data).first;
}

auto wrap_role(runir::kr::description_logic::Repository& repository, auto role)
{
    auto data = urd::data<runir::kr::description_logic::Constructor<runir::kr::description_logic::RoleTag>>(role.index(), false);
    return repository.insert(data).first;
}

}  // namespace

TEST(RunirTests, SyntacticComplexityRecursesIntoConceptChildren)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto repository_features = std::make_shared<runir::kr::features::Repository>(planning_domain.repository());
    auto repository = repository_features->pointer<runir::kr::description_logic::Repository>();
    auto& repo = *repository;

    auto universal_data =
        urd::data<runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::UniversalTag>>();
    const auto universal = wrap_role(repo, repo.insert(universal_data).first);
    auto inverse_data = urd::data<runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::InverseTag>>(
        universal.index());
    const auto inverse = wrap_role(repo, repo.insert(inverse_data).first);

    auto at_least_data = urd::data<
        runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::AtLeastNumberRestrictionTag>>(
        1,
        inverse.index());
    const auto at_least = repo.insert(at_least_data).first;
    EXPECT_EQ(runir::kr::description_logic::semantics::syntactic_complexity(at_least), 3);

    auto objects = urd::Store<urd::sequence<urd::index<tyr::formalism::Object>>, urd::flat> {};
    objects.push_back(planning_domain.domain().constants().front().index());
    auto fillers_data =
        urd::data<runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::RoleFillersTag>>(
            inverse.index(),
            objects);
    const auto fillers = repo.insert(fillers_data).first;
    EXPECT_EQ(runir::kr::description_logic::semantics::syntactic_complexity(fillers), 3);

    const auto fillers_constructor = wrap_concept(repo, fillers);
    auto qualified_data =
        urd::data<runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily,
                                                        runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag>>(1,
                                                                                                                             inverse.index(),
                                                                                                                             fillers_constructor.index());
    EXPECT_EQ(runir::kr::description_logic::semantics::syntactic_complexity(repo.insert(qualified_data).first), 6);
}

}  // namespace runir::tests
