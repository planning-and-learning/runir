# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Indexical concept policies (docs/concept-policies.rst): concept rules and histories in policy modules."""

import gc
from collections.abc import Sequence
from datetime import timedelta

import pytest
from pypddl.formalism import ParserOptions
from pypddl_datasets import data_root
from pytyr.formalism import Parser
from pytyr.planning import lifted
from pyyggdrasil.execution import ExecutionContext
from pyyggdrasil.serialization import Dictionaries
from relation_utils import values

from policy_execution_utils import (
    ProgramState,
    for_each_successor,
    initial_node,
    initial_program_state,
    make_state_context,
    make_environment,
    make_expander,
)
from pyrunir.datasets import GroundTaskSearchContext, LiftedTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, LiftedTaskContext
from pyrunir.kr import features
from pyrunir.kr import policy
from pyrunir.kr.description_logic.semantics import DenotationConcept, GroundStateEvaluationContext, LiftedStateEvaluationContext
from pyrunir.kr.policy import ProofStatus

PROGRAM = """(:program (:entry main)
  (:module (:symbol main) (:arguments) (:registers (:concept selected))
    (:entry start) (:memory start pick move drop done)
    (:features
      (:relation (:symbol candidates) (:expression
        (c_some (r_atomic_goal "at" true) (c_top))))
      (:relation (:symbol selected) (:expression (c_register selected)))
      (:relation (:symbol carried) (:expression
        (c_some (r_atomic_state "carry") (c_top))))
      (:relation (:symbol robot) (:expression (c_atomic_state "at-robby")))
      (:relation (:symbol delivered) (:expression
        (c_some (r_and (r_atomic_state "at") (r_atomic_goal "at" true)) (c_top))))
      (:numerical (:symbol selected_count) (:expression (n_count (c_register selected))))
      (:numerical (:symbol carried_count) (:expression
        (n_count (c_some (r_atomic_state "carry") (c_top)))))
      (:relation (:symbol locations) (:expression (q_atomic_state "at" (ball room)))))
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

TaskContext = GroundTaskContext | LiftedTaskContext
SearchOptions = policy.GroundProgramSearchOptions | policy.LiftedProgramSearchOptions
SearchResults = policy.GroundProgramProofResults | policy.LiftedProgramProofResults


def test_argument_position_binding_and_indexical_data() -> None:
    assert int(policy.ArgumentPosition()) == 0
    position = policy.ArgumentPosition(0)
    assert int(position) == position.value == 0
    for data_type in (policy.XConditionData, policy.XEffectData):
        data = data_type()
        data.object = position
        assert data.object == position


def context_and_program(kind: str, source: str = PROGRAM) -> tuple[TaskContext, policy.Program]:
    """Build a ground or lifted gripper task context and parse ``source`` as a policy program for it."""
    directory = data_root() / "classical" / "tests" / "gripper"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    task = lifted.Task(parser.parse_task(directory / "test-1.pddl", ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    context: TaskContext
    if kind == "Ground":
        context = GroundTaskContext(domain, GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution))
    else:
        context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
    return context, policy.parse_program(source, parser.domain(), domain.policy_repository)


def search_options(context: TaskContext) -> SearchOptions:
    """Return search options of the kind matching ``context``: an indexical program runs with throw_on_cycle."""
    options = policy.GroundProgramSearchOptions() if isinstance(context, GroundTaskContext) else policy.LiftedProgramSearchOptions()
    options.throw_on_cycle = True
    return options


def find_solution(context: TaskContext, program: policy.Program, options: SearchOptions) -> SearchResults:
    """Search with the solver of the kind matching ``context``."""
    if isinstance(context, GroundTaskContext):
        assert isinstance(options, policy.GroundProgramSearchOptions)
        return policy.find_ground_solution(context, program, options)
    assert isinstance(options, policy.LiftedProgramSearchOptions)
    return policy.find_lifted_solution(context, program, options)


def collect_steps(context: TaskContext, program: policy.Program, state: ProgramState) -> list[object]:
    """Return every successor step of ``state``."""
    steps: list[object] = []

    def emit(step: object) -> bool:
        steps.append(step)
        return True

    assert for_each_successor(make_expander(context, program), state, policy.ProgramSearchStatistics(), emit)
    return steps


@pytest.mark.parametrize("kind", ["Ground", "Lifted"])
@pytest.mark.parametrize("universal", [False, True])
def test_search_and_round_trip(kind: str, *, universal: bool) -> None:
    context, program = context_and_program(kind)
    domain = context.search_context.task.formalism_task().domain()
    assert policy.parse_program(str(program), domain, context.domain_context.policy_repository) == program
    assert program.entry_mod().indexical()
    options = search_options(context)
    options.universal = universal
    result = find_solution(context, program, options)
    assert result.status == ProofStatus.SUCCESS
    assert result.is_successful()
    assert result.statistics.num_expanded >= 4
    assert result.statistics.num_generated >= 4
    assert not result.deadend_states
    assert not result.open_states
    assert (result.plan is None) == universal


@pytest.mark.parametrize("kind", ["Ground", "Lifted"])
def test_indexical_programs_require_throw_on_cycle(kind: str) -> None:
    context, program = context_and_program(kind)
    options = search_options(context)
    options.throw_on_cycle = False
    with pytest.raises(ValueError, match="indexical"):
        find_solution(context, program, options)


Feature = features.FeatureRelation | features.FeatureBoolean | features.FeatureNumerical


def check_feature_complexity(features: Sequence[Feature], symbol: str, complexity: int) -> None:
    """Check the complexity of the feature named ``symbol`` and of its concrete feature."""
    feature = next(value for value in features if value.symbol() == symbol)
    assert feature.syntactic_complexity() == complexity
    assert feature.variant().syntactic_complexity() == complexity


def test_feature_complexity_uses_the_shared_description_logic_language() -> None:
    source = PROGRAM.replace(
        "(:relation (:symbol locations)",
        """(:relation (:symbol carrying) (:expression (r_atomic_state "carry")))
      (:boolean (:symbol populated) (:expression (b_nonempty (c_top))))
      (:relation (:symbol locations)""",
    )
    context, program = context_and_program("Lifted", source)
    module = program.entry_mod()
    cases = (
        (module.relation_features(), "candidates", 3),
        (module.relation_features(), "carrying", 1),
        (module.boolean_features(), "populated", 2),
        (module.numerical_features(), "selected_count", 2),
        (module.relation_features(), "locations", 1),
    )
    for features, symbol, complexity in cases:
        check_feature_complexity(features, symbol, complexity)
    total = sum(
        feature.syntactic_complexity()
        for features in (module.relation_features(), module.boolean_features(), module.numerical_features())
        for feature in features
    )
    assert module.syntactic_complexity() == total
    assert program.syntactic_complexity() == total
    domain = context.search_context.task.formalism_task().domain()
    assert policy.parse_program(str(program), domain, context.domain_context.policy_repository) == program


def check_loaded_features(
    module: policy.Module, state_context: GroundStateEvaluationContext | LiftedStateEvaluationContext
) -> None:
    """Check the features of the gripper program after loading the selected balls."""
    numericals = {feature.symbol(): feature for feature in module.numerical_features()}
    assert policy.evaluate(numericals["selected_count"], state_context).value() == 1
    assert policy.evaluate(numericals["carried_count"], state_context).value() == 0
    query = next(feature for feature in module.relation_features() if feature.symbol() == "locations")
    relation = policy.evaluate(query, state_context)
    assert relation.arity() == 2
    rows = {values(row) for row in relation.rows()}
    assert len(rows) == 2
    assert len({ball for ball, _ in rows}) == 2
    robot = next(feature for feature in module.relation_features() if feature.symbol() == "robot")
    assert {room for _, room in rows} == {int(room.index()) for room in policy.evaluate(robot, state_context).views()}


def check_history_tables(initial: ProgramState, loaded: ProgramState) -> None:
    """Check that the initial and loaded module states serialize with distinct histories."""
    dictionaries = Dictionaries()
    dictionaries.register_table(policy.ModuleState, "module_states", "m", fields=("histories",))
    dictionaries.register_table(policy.Histories, "histories", "h")
    dictionaries.register_table(
        DenotationConcept,
        "concepts",
        "c",
        project=lambda value: {"values": [obj.name() for obj in value.views()]},
    )
    assert dictionaries.serialize(initial.module_state()) == "m0"
    assert dictionaries.serialize(loaded.module_state()) == "m1"
    assert dictionaries.table(policy.ModuleState) == [{"histories": "h0"}, {"histories": "h1"}]
    history_rows = dictionaries.table(policy.Histories)
    assert isinstance(history_rows, list)
    assert len(history_rows) == 2


@pytest.mark.parametrize("kind", ["Ground", "Lifted"])
def test_histories_evaluation_and_owned_views(kind: str) -> None:
    """Check program state histories, evaluation and the lifetime of owned history views."""
    context, program = context_and_program(kind)
    expander = make_expander(context, program)
    initial = initial_program_state(expander, initial_node(context).state().unpack())
    assert all(len(history.views()) == 0 for history in initial.module_state().histories().concepts())
    (step,) = collect_steps(context, program, initial)
    loaded = step.target
    assert loaded.state() == initial.state()
    assert loaded != initial
    assert loaded.module_state().memory_state().name() == "pick"
    environment = make_environment(context, program)
    state_context = make_state_context(context, environment, loaded)
    check_loaded_features(loaded.module_state().mod(), state_context)
    assert len(collect_steps(context, program, loaded)) == 2
    histories = loaded.module_state().histories()
    counts = [len(history.views()) for history in histories.concepts()]
    assert sum(counts) == 1
    check_history_tables(initial, loaded)
    del context, program, environment, state_context, expander, initial, loaded, step
    gc.collect()
    assert [len(history.views()) for history in histories.concepts()] == counts


def test_modules_without_reset_section_have_no_histories() -> None:
    context, program = context_and_program("Lifted", PROGRAM.replace("(:reset-spo)", ""))
    assert not program.entry_mod().indexical()
    expander = make_expander(context, program)
    initial = initial_program_state(expander, initial_node(context).state().unpack())
    assert len(initial.module_state().histories().concepts()) == 0


@pytest.mark.parametrize("kind", ["Ground", "Lifted"])
def test_resource_limits(kind: str) -> None:
    context, program = context_and_program(kind)
    options = search_options(context)
    options.max_num_states = 0
    assert find_solution(context, program, options).status == ProofStatus.OUT_OF_STATES
    options.max_num_states = 100
    options.max_time = timedelta(0)
    assert find_solution(context, program, options).status == ProofStatus.OUT_OF_TIME


def test_serialization_fields_and_program_projection() -> None:
    _context, program = context_and_program("Lifted")
    assert "histories" in policy.ModuleState.Fields.__members__
    assert "effects" in policy.RuleLoadConcept.Fields.__members__
    assert "xeffects" in policy.RuleCrule.Fields.__members__
    pick = next(
        variant.variant()
        for transition in program.entry_mod().memory_transitions()
        for variant in transition
        if variant.symbol() == "pick"
    )
    assert isinstance(pick, policy.RuleCrule)
    (condition,) = pick.xconditions()
    dictionaries = Dictionaries()
    dictionaries.register_table(policy.XCondition, "conditions", "x")
    dictionaries.register_table(features.FeatureRelation, "features", "f", fields=())
    assert dictionaries.serialize(condition) == "x0"
    assert dictionaries.table(policy.XCondition) == [
        {
            "operation": "belongs",
            "object": 0,
            "feature": "f0",
        }
    ]
