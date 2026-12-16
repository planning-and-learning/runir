# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

from fixture_utils import record
from pytyr.formalism import PlanningDomain

from pyrunir.kr import description_logic, features


def test_value_and_view_constructors_build_equal_data(gripper_planning_domain: PlanningDomain) -> None:
    semantics = description_logic.semantics
    features_repository = features.Repository(gripper_planning_domain)
    repository = features_repository.description_logic_repository()

    top = repository.insert(semantics.ConceptSemanticTopData())[0]
    concept = repository.insert(record(semantics.ConstructorConceptData, variant=top.index()))[0]
    bot = repository.insert(semantics.ConceptSemanticBotData())[0]
    other = repository.insert(record(semantics.ConstructorConceptData, variant=bot.index()))[0]

    by_index = semantics.ConceptSemanticIntersectionData(concept.index(), other.index())
    by_view = record(semantics.ConceptSemanticIntersectionData, left_operand=concept, right_operand=other)
    assert by_index == by_view
    assert repository.insert(by_index)[0] == repository.insert(by_view)[0]


def test_view_variant_constructor_builds_equal_data(gripper_planning_domain: PlanningDomain) -> None:
    semantics = description_logic.semantics
    features_repository = features.Repository(gripper_planning_domain)
    repository = features_repository.description_logic_repository()

    top = repository.insert(semantics.ConceptSemanticTopData())[0]
    assert record(semantics.ConstructorConceptData, variant=top) == record(
        semantics.ConstructorConceptData, variant=top.index()
    )
