# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""One-memory modules: what were base sketches, each rule a policy rule from the one memory state to itself."""

from fixture_utils import read_fixture
from pytyr.formalism import PlanningDomain

from pyrunir.datasets import GroundTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, policy
from pyrunir.kr.classifier import parse_classifier
from pyrunir.kr.policy import ProofStatus


def test_one_memory_module_exposes_declared_features(gripper_planning_domain: PlanningDomain) -> None:
    repository = DomainContext(gripper_planning_domain).policy_repository
    module = policy.parse_module(
        read_fixture("kr/policy/description_logic/declared_features.module"), gripper_planning_domain, repository
    )

    assert [feature.symbol() for feature in module.boolean_features()] == []
    assert [feature.symbol() for feature in module.numerical_features()] == ["n_balls", "n_held"]


def test_france_et_al_aaai2021_gripper_module_solves_the_task(
    ground_gripper_search_context: GroundTaskSearchContext, gripper_planning_domain: PlanningDomain
) -> None:
    context = GroundTaskContext(DomainContext(gripper_planning_domain), ground_gripper_search_context)
    repository = context.domain_context.policy_repository
    description = policy.ModuleFactory.create_description(policy.ModuleSpecification.GRIPPER_FRANCE_ET_AL_AAAI2021)
    program = policy.parse_program(f"(:program (:entry gripper) {description})", gripper_planning_domain, repository)
    assert policy.structural_termination(program).is_terminating()

    for universal in (False, True):
        options = policy.GroundProgramSearchOptions()
        options.universal = universal
        result = policy.find_ground_solution(context, program, options)
        assert result.status == ProofStatus.SUCCESS
        assert result.deadend_states == []
        assert result.open_states == []

    options = policy.GroundProgramSearchOptions()
    options.classifier = parse_classifier(
        read_fixture("kr/classifier/always.classifier"),
        gripper_planning_domain,
        context.domain_context.classifier_repository,
    )
    classified = policy.find_ground_solution(context, program, options)
    assert classified.status == ProofStatus.FAILURE
    assert classified.graph.num_vertices == 1
    assert len(classified.deadend_states) == 1
