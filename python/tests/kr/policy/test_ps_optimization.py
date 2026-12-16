# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import pytest
from pypddl.formalism import ParserOptions
from pypddl_datasets import data_root
from pytyr.formalism import Parser, PlanningDomain
from pytyr.planning import lifted
from pytyr.planning.ground import SharedStateBuilderView
from pyyggdrasil.execution import ExecutionContext

from pyrunir.datasets import GroundTaskSearchContext, LiftedTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, LiftedTaskContext, classifier
from pyrunir.kr.description_logic import semantics
from pyrunir.kr import policy
from pyrunir.kr.features import FeatureNumerical, GroundStateContext
from pyrunir.kr.policy import ProofStatus
from pyrunir.kr.policy import parse_module, parse_program
from pyrunir.kr.classifier import classify
from pyrunir.kr.classifier import parse_classifier

# Optimization replans a generic join over two atoms as a binary join, so every object below changes.
_LOCATED = (
    "(q_generic_join (ball room) (ball room) "
    '(q_atomic_state "at" (ball room)) (q_concept ball (c_atomic_state "ball")))'
)
_GOALS = (
    "(q_generic_join (ball room) (ball room) "
    '(q_atomic_goal "at" true (ball room)) (q_concept ball (c_atomic_state "ball")))'
)


def _ground(
    gripper_planning_domain: PlanningDomain,
    ground_gripper_search_context: GroundTaskSearchContext,
) -> tuple[DomainContext, GroundTaskContext, SharedStateBuilderView]:
    """Return the gripper domain context, ground task context, and initial state."""
    domain = DomainContext(gripper_planning_domain)
    task = GroundTaskContext(domain, ground_gripper_search_context)
    state = ground_gripper_search_context.state_repository.initial_state(ground_gripper_search_context.axiom_evaluator)
    return domain, task, state


def _count(feature: FeatureNumerical, context: GroundStateContext) -> int:
    """Evaluate an ``n_count`` feature: the number of rows of the query it measures."""
    return policy.evaluate(feature, context).value()


_MODULE_HEAD = "(:module (:symbol m) (:arguments) (:registers) (:entry s) (:memory s) "


def test_policy_module(
    gripper_planning_domain: PlanningDomain, ground_gripper_search_context: GroundTaskSearchContext
) -> None:
    domain, task, state = _ground(gripper_planning_domain, ground_gripper_search_context)
    context = GroundStateContext(
        semantics.GroundStateEvaluationContext(
            state, task.description_logic_builder, semantics.EvaluationStorage(task.description_logic_denotation_repository)
        )
    )
    source = (
        _MODULE_HEAD + f"(:features (:numerical (:symbol located) (:expression (n_count {_LOCATED})))) "
        "(:rules (:rule (:symbol step) (:expression (:source-memory s) (:target-memory s) "
        "(:policy (:conditions) (:effects (decreases located)))))))"
    )
    module = parse_module(source, gripper_planning_domain, domain.policy_repository)
    statistics = policy.collect_query_statistics(module, [context])
    assert statistics.num_leaves() == 2
    for optimized in (
        policy.optimize(module, domain.policy_repository),
        policy.optimize(module, domain.policy_repository, statistics),
    ):
        assert optimized != module
        # Rules must refer to the rewritten features, or printing and parsing would not round-trip.
        assert parse_module(str(optimized), gripper_planning_domain, domain.policy_repository) == optimized
        before = _count(module.numerical_features()[0], context)
        after = _count(optimized.numerical_features()[0], context)
        assert before == after
    plain = parse_module(_MODULE_HEAD + "(:features) (:rules))", gripper_planning_domain, domain.policy_repository)
    assert policy.optimize(plain, domain.policy_repository) == plain


def test_statistics_warn_about_leaves_empty_in_every_sample(
    gripper_planning_domain: PlanningDomain, ground_gripper_search_context: GroundTaskSearchContext
) -> None:
    domain, task, state = _ground(gripper_planning_domain, ground_gripper_search_context)
    context = GroundStateContext(
        semantics.GroundStateEvaluationContext(
            state, task.description_logic_builder, semantics.EvaluationStorage(task.description_logic_denotation_repository)
        )
    )
    carried = '(q_atomic_state "carry" (ball gripper))'  # no ball is carried in the initial state
    module = parse_module(
        "".join(
            (
                _MODULE_HEAD + "(:features (:numerical (:symbol carried) (:expression ",
                f'(n_count (q_join {carried} (q_concept ball (c_atomic_state "ball"))))))) (:rules))',
            )
        ),
        gripper_planning_domain,
        domain.policy_repository,
    )
    with pytest.warns(UserWarning, match="was empty in all 1 samples"):
        statistics = policy.collect_query_statistics(module, [context])
    assert statistics.num_leaves() == 2
    optimized = policy.optimize(module, domain.policy_repository, statistics)
    assert _count(optimized.numerical_features()[0], context) == 0


def test_policy_program(
    gripper_planning_domain: PlanningDomain, ground_gripper_search_context: GroundTaskSearchContext
) -> None:
    domain, task, state = _ground(gripper_planning_domain, ground_gripper_search_context)
    context = GroundStateContext(
        semantics.GroundStateEvaluationContext(
            state, task.description_logic_builder, semantics.EvaluationStorage(task.description_logic_denotation_repository)
        )
    )
    source = (
        "(:program (:entry root) (:module (:symbol root) (:arguments) (:registers) (:entry m0) (:memory m0) "
        f"(:features (:numerical (:symbol located) (:expression (n_count {_LOCATED})))) "
        "(:rules (:rule (:symbol step) (:expression (:source-memory m0) (:target-memory m0) "
        "(:policy (:conditions) (:effects (decreases located))))))))"
    )
    program = parse_program(source, gripper_planning_domain, domain.policy_repository)
    statistics = policy.collect_query_statistics(program, [context])
    assert statistics.num_leaves() == 2
    for optimized in (
        policy.optimize(program, domain.policy_repository),
        policy.optimize(program, domain.policy_repository, statistics),
    ):
        assert optimized != program
        # The rule lives in the module's memory transitions; a missed rule would keep the old feature.
        assert parse_program(str(optimized), gripper_planning_domain, domain.policy_repository) == optimized
        before = _count(program.entry_mod().numerical_features()[0], context)
        after = _count(optimized.entry_mod().numerical_features()[0], context)
        assert before == after
    module = program.entry_mod()
    assert policy.optimize(module, domain.policy_repository) != module
    # Sampling one state at a time gives the statistics of the batch call.
    sampler = policy.query_statistics_sampler(program)
    sampler.add(context)
    sampled = sampler.finish()
    assert sampled.num_leaves() == statistics.num_leaves()
    assert policy.optimize(program, domain.policy_repository, sampled) == policy.optimize(
        program, domain.policy_repository, statistics
    )


_INDEXICAL_PROGRAM = f"""(:program (:entry main)
  (:module (:symbol main) (:arguments) (:registers (:concept selected))
    (:entry start) (:memory start pick move drop done)
    (:features
      (:relation (:symbol candidates) (:expression (c_project ball {_GOALS})))
      (:relation (:symbol selected) (:expression (c_register selected)))
      (:relation (:symbol carried) (:expression (c_some (r_atomic_state "carry") (c_top))))
      (:relation (:symbol robot) (:expression (c_atomic_state "at-robby")))
      (:relation (:symbol delivered) (:expression
        (c_some (r_and (r_atomic_state "at") (r_atomic_goal "at" true)) (c_top))))
      (:numerical (:symbol selected_count) (:expression (n_count (c_register selected))))
      (:numerical (:symbol carried_count) (:expression (n_count (c_some (r_atomic_state "carry") (c_top))))))
    (:rules
      (:rule (:symbol load) (:expression (:source-memory start) (:target-memory pick)
        (:load (:conditions) (:relation candidates) (:register (:concept selected))
          (:effects (increases selected_count)))))
      (:rule (:symbol pick) (:expression (:source-memory pick) (:target-memory move)
        (:crule (:action "pick") (:arguments ball room gripper) (:conditions)
          (:xconditions (belongs (:argument ball) (:relation selected)))
          (:xeffects (enter (:argument ball) (:relation carried)))
          (:effects (increases carried_count)))))
      (:rule (:symbol move) (:expression (:source-memory move) (:target-memory drop)
        (:crule (:action "move") (:arguments from to) (:conditions)
          (:xconditions) (:xeffects (enter (:argument to) (:relation robot))) (:effects))))
      (:rule (:symbol drop) (:expression (:source-memory drop) (:target-memory done)
        (:crule (:action "drop") (:arguments ball room gripper) (:conditions)
          (:xconditions (belongs (:argument ball) (:relation selected)))
          (:xeffects (enter (:argument ball) (:relation delivered)))
          (:effects (decreases carried_count))))))
    (:reset-spo)))
"""


@pytest.mark.parametrize("kind", ["Ground", "Lifted"])
def test_indexical_program(kind: str) -> None:
    directory = data_root() / "classical" / "tests" / "gripper"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    task = lifted.Task(parser.parse_task(directory / "test-1.pddl", ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    program = policy.parse_program(_INDEXICAL_PROGRAM, parser.domain(), domain.policy_repository)
    optimized = policy.optimize(program, domain.policy_repository)
    assert optimized != program
    assert policy.parse_program(str(optimized), parser.domain(), domain.policy_repository) == optimized
    if kind == "Ground":
        ground_context = GroundTaskContext(
            domain, GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution)
        )
        ground_options = policy.GroundProgramSearchOptions()
        ground_options.throw_on_cycle = True
        statuses = [
            policy.find_ground_solution(ground_context, candidate, ground_options).status
            for candidate in (program, optimized)
        ]
    else:
        lifted_context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
        lifted_options = policy.LiftedProgramSearchOptions()
        lifted_options.throw_on_cycle = True
        statuses = [
            policy.find_lifted_solution(lifted_context, candidate, lifted_options).status
            for candidate in (program, optimized)
        ]
    assert statuses == [ProofStatus.SUCCESS] * 2


def test_classifier(
    gripper_planning_domain: PlanningDomain, ground_gripper_search_context: GroundTaskSearchContext
) -> None:
    domain, task, state = _ground(gripper_planning_domain, ground_gripper_search_context)
    context = GroundStateContext(
        semantics.GroundStateEvaluationContext(
            state, task.description_logic_builder, semantics.EvaluationStorage(task.description_logic_denotation_repository)
        )
    )
    source = (
        f"(:classifier (:symbol root) (:features (:boolean (:symbol located) (:expression (b_nonempty {_LOCATED})))) "
        "(:expression (or (and located))))"
    )
    parsed = parse_classifier(source, gripper_planning_domain, domain.policy_repository)
    statistics = classifier.collect_query_statistics(parsed, [context])
    assert statistics.num_leaves() == 2
    for optimized in (
        classifier.optimize(parsed, domain.policy_repository),
        classifier.optimize(parsed, domain.policy_repository, statistics),
    ):
        assert optimized != parsed
        assert parse_classifier(str(optimized), gripper_planning_domain, domain.policy_repository) == optimized
        assert classify(optimized, context) == classify(parsed, context)
