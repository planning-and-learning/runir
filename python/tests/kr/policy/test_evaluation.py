# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import gc
import sys
from dataclasses import dataclass
from datetime import timedelta
from pathlib import Path
from typing import Literal, TypeAlias

import pytest
from policy_execution_utils import (
    StateContext,
    ExecutionStep,
    Expander,
    Outcome,
    PlanningState,
    ProgramState,
    TaskContext,
    apply_choice,
    collect_steps,
    for_each_successor,
    initial_node,
    initial_program_state,
    make_state_context,
    make_environment,
    make_expander,
)
from fixture_utils import FIXTURE_ROOT, read_fixture
from pypddl.formalism import ParserOptions
from pypddl_datasets import data_root
from pytyr.formalism import Object, Parser, PlanningDomain
from pytyr.planning import ground, lifted
from pyyggdrasil.execution import ExecutionContext

from pyrunir.datasets import GroundTaskSearchContext, LiftedTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, LiftedTaskContext
from pyrunir.kr.dl import semantics
from pyrunir.kr.dl.semantics import (
    CallArguments,
    CallArgumentsData,
    DenotationBoolean,
    RegisterValues,
    RegisterValuesData,
)
from pyrunir.kr import policy
from pyrunir.kr.policy import ProofStatus
from pyrunir.kr.policy import parse_program
from pyrunir.kr.classifier import parse_classifier

SearchOptions: TypeAlias = policy.GroundProgramSearchOptions | policy.LiftedProgramSearchOptions
ProofResults: TypeAlias = policy.GroundProgramProofResults | policy.LiftedProgramProofResults

PROGRAM = """(:program
  (:entry root)
  (:module
    (:symbol root) (:arguments) (:registers)
    (:entry m0) (:memory m0 m1)
    (:features
      (:concept (:symbol balls) (:expression (c_atomic_state "ball")))
      (:role (:symbol locations) (:expression (r_atomic_state "at")))
      (:boolean (:symbol present)
        (:expression (b_nonempty (c_atomic_state "ball"))))
      (:numerical (:symbol count)
        (:expression (n_count (c_atomic_state "ball")))))
    (:rules
      (:rule (:symbol call) (:expression
        (:source-memory m0) (:target-memory m1)
        (:call (:conditions) (:callee child)
          (:arguments balls locations present count)
          (:effects))))))
  (:module
    (:symbol child)
    (:arguments (:concept B) (:role A) (:boolean flag) (:numerical count))
    (:registers (:concept selected) (:role location))
    (:entry m0) (:memory m0 m1 m2)
    (:features
      (:concept (:symbol balls) (:expression (c_argument B)))
      (:role (:symbol locations) (:expression (r_argument A)))
      (:boolean (:symbol argument_flag) (:expression (b_argument flag)))
      (:boolean (:symbol concept_match)
        (:expression (b_nonempty (c_and (c_argument B) (c_register selected)))))
      (:boolean (:symbol role_match)
        (:expression (b_nonempty (r_and (r_argument A) (r_register location)))))
      (:boolean (:symbol selected_goal_ball)
        (:expression (b_nonempty (c_and (c_register selected)
          (c_some (r_atomic_goal "at" true) (c_top))))))
      (:numerical (:symbol argument_count) (:expression (n_argument count)))
      (:numerical (:symbol argument_size) (:expression (n_count (c_argument B))))
      (:numerical (:symbol concept_register_size)
        (:expression (n_count (c_register selected))))
      (:numerical (:symbol role_register_size)
        (:expression (n_count (r_register location))))
      (:numerical (:symbol nearby_balls)
        (:expression (n_count (c_and (c_argument B)
          (c_some (r_atomic_state "at") (c_atomic_state "at-robby")))))))
    (:rules
      (:rule (:symbol load_ball) (:expression
        (:source-memory m0) (:target-memory m1)
        (:load (:conditions) (:concept balls) (:register (:concept selected)))))
      (:rule (:symbol load_location) (:expression
        (:source-memory m1) (:target-memory m2)
        (:load (:conditions) (:role locations) (:register (:role location)))))
      (:rule (:symbol move_away) (:expression
        (:source-memory m2) (:target-memory m2)
        (:policy (:conditions) (:effects (decreases nearby_balls))))))))
"""


def _state_context(
    state: PlanningState,
    builder: semantics.Builder,
    storage: semantics.EvaluationStorage,
    arguments: CallArguments,
    registers: RegisterValues,
) -> StateContext:
    if isinstance(state, ground.StateBuilderView):
        return semantics.GroundStateEvaluationContext(state, builder, storage, arguments, registers)
    return semantics.LiftedStateEvaluationContext(state, builder, storage, arguments, registers)


def _same_state(first: PlanningState, second: PlanningState) -> bool:
    if isinstance(first, ground.StateBuilderView):
        assert isinstance(second, ground.StateBuilderView)
        return first == second
    assert isinstance(second, lifted.StateBuilderView)
    return first == second


def _options(kind: Literal["ground", "lifted"]) -> SearchOptions:
    return policy.GroundProgramSearchOptions() if kind == "ground" else policy.LiftedProgramSearchOptions()


def _find_solution(task_context: TaskContext, program: policy.Program, options: SearchOptions) -> ProofResults:
    if isinstance(task_context, GroundTaskContext):
        assert isinstance(options, policy.GroundProgramSearchOptions)
        return policy.find_ground_solution(task_context, program, options)
    assert isinstance(options, policy.LiftedProgramSearchOptions)
    return policy.find_lifted_solution(task_context, program, options)


def _object(value: object) -> Object:
    assert isinstance(value, Object)
    return value


def _object_pair(value: object) -> tuple[Object, Object]:
    match value:
        case (Object() as first, Object() as second):
            return first, second
        case _:
            raise AssertionError(value)


@dataclass(frozen=True)
class OrderCase:
    """A Choose order with the expected search statistics."""

    order: str
    expected: int
    depth: int
    width: int


def _task_context(
    kind: Literal["ground", "lifted"],
) -> tuple[GroundTaskContext | LiftedTaskContext, PlanningDomain]:
    directory = data_root() / "classical" / "tests" / "gripper"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    task = lifted.Task(parser.parse_task(directory / "test-1.pddl", ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    if kind == "ground":
        return GroundTaskContext(
            domain,
            GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution),
        ), parser.domain()
    return LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution)), parser.domain()


def _loaded_frame(
    kind: Literal["ground", "lifted"], source: str = PROGRAM
) -> tuple[TaskContext, policy.Program, Expander, ProgramState]:
    task_context, domain = _task_context(kind)
    program = parse_program(
        source,
        domain,
        task_context.domain_context.policy_repository,
    )
    expander = make_expander(task_context, program)
    initial = initial_program_state(expander, initial_node(task_context).state().unpack())
    child = collect_steps(expander, initial)[0].target
    with_concept = collect_steps(expander, child)[0].target
    loaded = collect_steps(expander, with_concept)[0].target
    return task_context, program, expander, loaded


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize(
    "value_kind", ["concept_register", "role_register", "argument", "concept_iterator", "role_iterator"]
)
def test_nested_borrowed_values_retain_owner_after_container_scope(
    kind: Literal["ground", "lifted"], value_kind: str
) -> None:
    def extract() -> tuple[Object | DenotationBoolean, str | bool]:
        _task, _program, _expander, loaded = _loaded_frame(kind)
        if value_kind.endswith("register"):
            registers = loaded.module_state().registers()
            before = sys.getrefcount(registers)
            if value_kind == "concept_register":
                value = next(value for value in registers.concept_values() if value is not None)
            else:
                value = next(value for value in registers.role_values() if value is not None)[0]
            assert sys.getrefcount(registers) > before
            return value, value.name()
        arguments = loaded.module_state().arguments()
        if value_kind == "argument":
            before = sys.getrefcount(arguments)
            boolean = arguments.boolean_arguments()[0]
            assert sys.getrefcount(arguments) > before
            return boolean, boolean.value()
        if value_kind == "concept_iterator":
            concepts = arguments.concept_arguments()[0]
            before = sys.getrefcount(concepts)
            concept_views = concepts.views()
            value = concept_views[0]
            del concept_views
            assert sys.getrefcount(concepts) > before
            return value, value.name()
        roles = arguments.role_arguments()[0]
        before = sys.getrefcount(roles)
        role_views = roles.views()
        value = role_views[0][0]
        del role_views
        assert sys.getrefcount(roles) > before
        return value, value.name()

    value, expected = extract()
    gc.collect()
    assert (value.value() if isinstance(value, DenotationBoolean) else value.name()) == expected


def test_call_rule_arguments_preserve_feature_views_and_order() -> None:
    _task_context, program, _expander, _loaded = _loaded_frame("lifted")
    module = program.entry_mod()
    rule = module.memory_transitions()[0][0].variant()
    assert isinstance(rule, policy.RuleCall)
    arguments = rule.arguments()
    assert arguments == [
        module.concept_features()[0],
        module.role_features()[0],
        module.boolean_features()[0],
        module.numerical_features()[0],
    ]


CALL_EFFECTS_PROGRAM = """(:program (:entry root)
  (:module (:symbol root) (:arguments) (:registers) (:entry m0) (:memory m0 m1)
    (:features (:numerical (:symbol balls) (:expression (n_count (c_atomic_state "ball")))))
    (:rules (:rule (:symbol to_leaf) (:expression (:source-memory m0) (:target-memory m1)
      (:call (:conditions) (:callee leaf) (:arguments) (:effects {effects}))))))
  (:module (:symbol leaf) (:arguments) (:registers) (:entry m0) (:memory m0) (:features) (:rules)))"""


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize(("effects", "status"), [("(unchanged balls)", "restored_caller"), ("(decreases balls)", "failure")])
def test_call_effects_are_checked_at_the_return(kind: Literal["ground", "lifted"], effects: str, status: str) -> None:
    """The callee returns at once, leaving the planning state as it was: the return keeps `unchanged`, fails `decreases`."""
    task_context, domain = _task_context(kind)
    program = parse_program(CALL_EFFECTS_PROGRAM.format(effects=effects), domain, task_context.domain_context.policy_repository)
    expander = make_expander(task_context, program)
    initial = initial_program_state(expander, initial_node(task_context).state().unpack())
    (call,) = collect_steps(expander, initial)
    assert call.status == "applied"
    (returned,) = collect_steps(expander, call.target)
    assert returned.status == status


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_module_state_and_suspended_caller_preserve_fields_and_dependencies(kind: Literal["ground", "lifted"]) -> None:
    task_context, program, expander, loaded = _loaded_frame(kind)
    references = sys.getrefcount(loaded)
    module_state = loaded.module_state()
    assert isinstance(module_state, policy.ModuleState)
    assert sys.getrefcount(loaded) > references
    assert len({module_state, loaded.module_state()}) == 1
    assert module_state.memory_state().name() == "m2"
    caller = loaded.call_stack()
    assert isinstance(caller, policy.CallStack)
    assert caller.module_state().mod() == program.entry_mod()
    assert caller.module_state().memory_state().name() == "m1"
    assert caller.caller() is None
    assert caller.module_state().registers().concept_values() == []
    assert caller.module_state().arguments().concept_arguments() == []
    del task_context, program, expander, loaded
    gc.collect()
    assert len(module_state.arguments().concept_arguments()) == 1
    assert module_state.registers().concept_values()[0] is not None
    assert module_state.registers().role_values()[0] is not None
    assert caller.module_state().memory_state().name() == "m1"


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_evaluation_restores_arguments_registers_and_owns_dependencies(
    kind: Literal["ground", "lifted"],
) -> None:
    task_context, program, expander, loaded = _loaded_frame(kind)
    frame = loaded.module_state()
    assert len(frame.arguments().concept_arguments()) == 1
    assert len(frame.arguments().role_arguments()) == 1
    assert len(frame.arguments().boolean_arguments()) == 1
    assert len(frame.arguments().numerical_arguments()) == 1
    assert frame.registers().concept_values()[0] is not None
    assert frame.registers().role_values()[0] is not None

    environment = make_environment(task_context, program)
    references = sys.getrefcount(environment)
    storage = environment.dl_caches()
    target_storage = environment.dl_target_caches()
    assert storage is not target_storage
    assert sys.getrefcount(environment) > references
    del storage, target_storage
    state_context = make_state_context(environment, loaded)
    booleans = {feature.variant().symbol(): feature for feature in frame.mod().boolean_features()}
    numericals = {feature.variant().symbol(): feature for feature in frame.mod().numerical_features()}
    expected = {
        "argument_count": 2,
        "argument_size": 2,
        "concept_register_size": 1,
        "role_register_size": 1,
        "nearby_balls": 2,
    }
    expected_booleans = {
        "argument_flag": True,
        "concept_match": True,
        "role_match": True,
        "selected_goal_ball": False,
    }
    assert {name: policy.evaluate(feature, state_context).value() for name, feature in booleans.items()} == expected_booleans
    assert {name: policy.evaluate(feature, state_context).value() for name, feature in numericals.items()} == expected
    concept = policy.evaluate(frame.mod().concept_features()[0], state_context)
    role = policy.evaluate(frame.mod().role_features()[0], state_context)
    boolean = policy.evaluate(booleans["argument_flag"], state_context)
    numerical = policy.evaluate(numericals["argument_count"], state_context)
    assert concept == frame.arguments().concept_arguments()[0]
    assert role == frame.arguments().role_arguments()[0]
    assert boolean == frame.arguments().boolean_arguments()[0]
    assert numerical == frame.arguments().numerical_arguments()[0]
    child = collect_steps(expander, initial_program_state(expander, initial_node(task_context).state().unpack()))[
        0
    ].target
    other_concept = collect_steps(expander, child)[1].target
    other_frame = collect_steps(expander, other_concept)[0].target
    assert _same_state(other_frame.state().unpack(), loaded.state().unpack())
    environment.reset_source()
    other_state_context = make_state_context(environment, other_frame)
    assert policy.evaluate(booleans["selected_goal_ball"], other_state_context).value() is True
    environment.reset_source()
    assert policy.evaluate(booleans["selected_goal_ball"], state_context).value() is False
    del child, other_concept, other_frame, other_state_context

    def moves_to_roomb(step: ExecutionStep) -> bool:
        transition = step.state_transition
        assert transition is not None
        action = transition.action
        return action.relation().name() == "move" and action.resolve_objects()[-1].name() == "roomb"

    moved = next(step.target for step in collect_steps(expander, loaded) if moves_to_roomb(step))
    environment.reset_source()
    state_context = make_state_context(environment, moved)
    assert policy.evaluate(numericals["nearby_balls"], state_context).value() == 0
    assert policy.evaluate(numericals["argument_count"], state_context).value() == 2
    assert {name: policy.evaluate(feature, state_context).value() for name, feature in booleans.items()} == expected_booleans
    environment.reset_source()
    state_context = make_state_context(environment, loaded)
    assert policy.evaluate(numericals["nearby_balls"], state_context).value() == 2

    del task_context, program, expander, loaded, frame
    del moved
    gc.collect()
    assert {name: policy.evaluate(feature, state_context).value() for name, feature in numericals.items()} == expected
    assert {name: policy.evaluate(feature, state_context).value() for name, feature in booleans.items()} == expected_booleans
    del state_context, environment, booleans, numericals
    gc.collect()
    assert {obj.name() for obj in concept.views()} == {"ball1", "ball2"}
    assert {(first.name(), second.name()) for first, second in role.views()} == {
        ("ball1", "rooma"),
        ("ball2", "rooma"),
    }
    assert boolean.value() is True
    assert numerical.value() == 2


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_state_evaluation_context_retains_program_state_and_environment(
    kind: Literal["ground", "lifted"],
) -> None:
    task_context, program, expander, loaded = _loaded_frame(kind)
    environment = make_environment(task_context, program)
    state_references = sys.getrefcount(loaded)
    environment_references = sys.getrefcount(environment)

    context = make_state_context(environment, loaded)
    assert sys.getrefcount(loaded) > state_references
    assert sys.getrefcount(environment) > environment_references
    boolean = loaded.module_state().mod().boolean_features()[0]
    numerical = loaded.module_state().mod().numerical_features()[0]
    del task_context, program, expander, loaded, environment
    gc.collect()
    assert policy.evaluate(boolean, context).value() is True
    assert policy.evaluate(numerical, context).value() == 2


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_state_evaluation_contexts_borrow_distinct_call_arguments(
    kind: Literal["ground", "lifted"],
) -> None:
    task_context, program, expander, loaded = _loaded_frame(kind)
    initial = initial_program_state(expander, initial_node(task_context).state().unpack())
    environment = make_environment(task_context, program)
    contexts = [
        make_state_context(environment, loaded),
        make_state_context(environment, initial),
    ]
    features = [
        loaded.module_state().mod().numerical_features()[0],
        initial.module_state().mod().numerical_features()[0],
    ]
    del loaded, initial
    gc.collect()
    for position in (0, 1, 0):
        environment.reset_source()
        assert policy.evaluate(features[position], contexts[position]).value() == 2


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_more_than_four_registers_and_interned_binding_views(kind: Literal["ground", "lifted"]) -> None:
    declarations = " ".join(f"(:concept spare{i}) (:role spare_role{i})" for i in range(5))
    source = PROGRAM.replace(
        "(:registers (:concept selected) (:role location))",
        f"(:registers {declarations} (:concept selected) (:role location))",
    )
    task_context, program, _expander, loaded = _loaded_frame(kind, source)
    concept_values = loaded.module_state().registers().concept_values()
    role_values = loaded.module_state().registers().role_values()
    assert len(concept_values) == len(role_values) == 6
    assert concept_values[:5] == role_values[:5] == [None] * 5
    assert concept_values[5] is not None
    assert role_values[5] is not None
    features = {feature.variant().symbol(): feature for feature in loaded.module_state().mod().numerical_features()}
    environment = make_environment(task_context, program)
    context = make_state_context(environment, loaded)
    assert policy.evaluate(features["concept_register_size"], context).value() == 1
    assert policy.evaluate(features["role_register_size"], context).value() == 1

    arguments = CallArgumentsData()
    module_arguments = loaded.module_state().arguments()
    arguments.concept_arguments = [value.index() for value in module_arguments.concept_arguments()]
    arguments.role_arguments = [value.index() for value in module_arguments.role_arguments()]
    arguments.boolean_arguments = [value.index() for value in module_arguments.boolean_arguments()]
    arguments.numerical_arguments = [value.index() for value in module_arguments.numerical_arguments()]
    registers = RegisterValuesData()
    registers.concept_values = [None] * 5 + [concept_values[5].index()]
    first, second = role_values[5]
    expected_roles = [None] * 5 + [(first.index(), second.index())]
    registers.role_values = expected_roles
    assert registers.role_values == expected_roles
    repository = task_context.dl_denotation_repository
    argument_view = repository.insert(arguments)[0]
    register_view = repository.insert(registers)[0]
    assert isinstance(argument_view, CallArguments)
    assert isinstance(register_view, RegisterValues)
    assert repository.insert(arguments)[0] == argument_view == loaded.module_state().arguments()
    assert repository.insert(registers)[0] == register_view == loaded.module_state().registers()
    assert len({argument_view, loaded.module_state().arguments()}) == 1
    assert len({register_view, loaded.module_state().registers()}) == 1
    storage = semantics.EvaluationStorage(repository)
    context = _state_context(loaded.state().unpack(), task_context.dl_builder, storage, argument_view, register_view)
    assert policy.evaluate(features["argument_count"], context).value() == 2
    assert policy.evaluate(features["concept_register_size"], context).value() == 1
    assert policy.evaluate(features["role_register_size"], context).value() == 1
    registers.concept_values = [None] * 6
    registers.role_values = [None] * 6
    empty_register_view = repository.insert(registers)[0]
    assert empty_register_view != register_view
    storage.reset_dynamic()
    assert policy.evaluate(features["concept_register_size"], context).value() == 1
    assert policy.evaluate(features["role_register_size"], context).value() == 1
    context = _state_context(
        loaded.state().unpack(),
        task_context.dl_builder,
        storage,
        argument_view,
        empty_register_view,
    )
    storage.reset_dynamic()
    assert policy.evaluate(features["concept_register_size"], context).value() == 0
    assert policy.evaluate(features["role_register_size"], context).value() == 0
    del arguments, registers, argument_view, register_view, empty_register_view
    gc.collect()
    storage.reset_dynamic()
    assert policy.evaluate(features["argument_count"], context).value() == 2


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_choice_callbacks_filter_effects_and_keep_independent_cursors(kind: Literal["ground", "lifted"]) -> None:
    task_context, domain = _task_context(kind)
    source = (
        PROGRAM.replace("(:load", "(:choose")
        .replace(
            "(:register (:concept selected))",
            "(:register (:concept selected)) (:effects (increases concept_register_size))",
        )
        .replace(
            "(:register (:role location))",
            "(:register (:role location)) (:effects (increases role_register_size))",
        )
    )
    program = parse_program(source, domain, task_context.domain_context.policy_repository)
    expander = make_expander(task_context, program)
    child = collect_steps(expander, initial_program_state(expander, initial_node(task_context).state().unpack()))[
        0
    ].target
    statistics = policy.ProgramSearchStatistics()

    def bindings(state: ProgramState, choice_type: type[policy.ConceptChoice | policy.RoleChoice]) -> list[ExecutionStep]:
        choices: list[Outcome] = []

        def emit(choice: Outcome) -> bool:
            choices.append(choice)
            return True

        generated = statistics.num_generated
        assert for_each_successor(expander, state, statistics, emit)
        assert statistics.num_generated == generated
        (choice,) = choices
        assert isinstance(choice, choice_type)
        assert choice.rule is not None
        assert choice.count() == 2
        expected = choice.bindings
        result: list[ExecutionStep] = []
        for value in expected:
            assert not choice.exhausted()
            assert choice.current() == value
            result.append(apply_choice(expander, state, choice, statistics))
            choice.advance()
        assert choice.exhausted()
        assert choice.bindings == expected
        assert statistics.num_generated == generated + len(result)
        with pytest.raises(IndexError):
            choice.current()
        with pytest.raises(IndexError):
            choice.advance()
        return result

    concept_steps = bindings(child, policy.ConceptChoice)
    assert len(concept_steps) == 2
    assert child.module_state().registers().concept_values()[0] is None
    selected: set[str] = set()
    for step in concept_steps:
        value = step.target.module_state().registers().concept_values()[0]
        assert value is not None
        selected.add(value.name())
    assert selected == {"ball1", "ball2"}
    for step in concept_steps:
        role_steps = bindings(step.target, policy.RoleChoice)
        assert len(role_steps) == 2
        assert step.target.module_state().registers().role_values()[0] is None
        for role_step in role_steps:
            assert _same_state(role_step.target.state().unpack(), child.state().unpack())
            assert role_step.target.module_state().registers().role_values()[0] is not None


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_choice_bindings_keep_pool_and_repositories_alive(kind: Literal["ground", "lifted"]) -> None:
    task_context, domain = _task_context(kind)
    program = parse_program(PROGRAM.replace("(:load", "(:choose"), domain, task_context.domain_context.policy_repository)
    expander = make_expander(task_context, program)
    child = collect_steps(expander, initial_program_state(expander, initial_node(task_context).state().unpack()))[
        0
    ].target
    statistics = policy.ProgramSearchStatistics()
    choices: list[Outcome] = []

    def emit(choice: Outcome) -> bool:
        choices.append(choice)
        return True

    references = sys.getrefcount(expander)
    for_each_successor(expander, child, statistics, emit)
    (concept_choice,) = choices
    assert isinstance(concept_choice, policy.ConceptChoice)
    assert sys.getrefcount(expander) > references
    with_concept = apply_choice(expander, child, concept_choice, statistics).target
    choices.clear()
    for_each_successor(expander, with_concept, statistics, emit)
    (role_choice,) = choices
    assert isinstance(role_choice, policy.RoleChoice)
    concept = _object(concept_choice.current())
    role = _object_pair(role_choice.current())
    concepts = concept_choice.bindings
    roles = role_choice.bindings
    names = concept.name(), tuple(value.name() for value in role)

    choices.clear()
    del expander, with_concept, child, program, task_context, domain
    gc.collect()
    assert concept_choice.current() == concept
    assert role_choice.current() == role
    del concept_choice, role_choice
    gc.collect()
    assert (concept.name(), tuple(value.name() for value in role)) == names
    assert concept in concepts
    assert role in roles


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_state_memorization_options(kind: Literal["ground", "lifted"]) -> None:
    options = _options(kind)
    assert options.state_memorization == policy.StateMemorization.ALL
    for mode in (policy.StateMemorization.NONE, policy.StateMemorization.CHOICE, policy.StateMemorization.ALL):
        options.state_memorization = mode
        assert options.state_memorization == mode
    assert options.evaluation == policy.FeatureEvaluation.DELTA
    for evaluation in (policy.FeatureEvaluation.FULL, policy.FeatureEvaluation.DELTA):
        options.evaluation = evaluation
        assert options.evaluation == evaluation


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize("mode", [policy.StateMemorization.NONE, policy.StateMemorization.CHOICE, policy.StateMemorization.ALL])
@pytest.mark.parametrize("evaluation", [policy.FeatureEvaluation.FULL, policy.FeatureEvaluation.DELTA])
def test_state_memorization_preserves_axiom_closure(
    tmp_path: Path, kind: Literal["ground", "lifted"], mode: policy.StateMemorization, evaluation: policy.FeatureEvaluation
) -> None:
    domain_source = read_fixture("kr/policy/choose/domain.pddl")
    domain_source = domain_source.replace(":requirements :strips", ":requirements :strips :derived-predicates")
    domain_source = domain_source.replace("(bad ?x)", "(bad ?x) (reached ?x)")
    domain_source = domain_source.rstrip()[:-1] + "\n(:derived (reached ?x) (at ?x)))\n"
    domain_path = tmp_path / "domain.pddl"
    domain_path.write_text(domain_source)
    task_path = tmp_path / "task.pddl"
    task_path.write_text(
        read_fixture("kr/policy/choose/task.pddl").replace("(:goal (at goal))", "(:goal (reached goal))")
    )
    parser = Parser(domain_path, ParserOptions())
    task = lifted.Task(parser.parse_task(task_path, ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    if kind == "ground":
        context = GroundTaskContext(
            domain, GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution)
        )
    else:
        context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
    program = parse_program(
        """(:program (:entry main)
      (:module (:symbol main) (:arguments) (:registers (:concept selected))
        (:entry m0) (:memory m0 m1 m2 m3)
        (:features
          (:concept (:symbol candidates) (:expression (c_atomic_state "candidate")))
          (:concept (:symbol here) (:expression (c_atomic_state "reached")))
          (:concept (:symbol goal) (:expression (c_atomic_goal "reached" true)))
          (:concept (:symbol target) (:expression (c_register selected))))
        (:rules
          (:rule (:symbol select) (:expression (:source-memory m0) (:target-memory m1)
            (:choose (:conditions) (:concept candidates) (:register (:concept selected)))))
          (:rule (:symbol move) (:expression (:source-memory m1) (:target-memory m2)
            (:do (:conditions) (:action "move") (:arguments here target) (:effects))))
          (:rule (:symbol finish) (:expression (:source-memory m2) (:target-memory m3)
            (:do (:conditions) (:action "move") (:arguments here goal) (:effects)))))))""",
        parser.domain(),
        domain.policy_repository,
    )
    options = _options(kind)
    options.state_memorization = mode
    options.evaluation = evaluation
    options.classifier = parse_classifier(
        """(:classifier (:symbol bad-location)
      (:features (:boolean (:symbol bad) (:expression
        (b_nonempty (c_and (c_atomic_state "reached") (c_atomic_state "bad"))))))
      (:expression (or (and bad))))""",
        parser.domain(),
        domain.policy_repository,
    )
    result = _find_solution(context, program, options)
    assert result.is_successful()
    assert result.plan is not None
    assert result.plan.length() == 2
    assert result.statistics.choice_depth == 1
    assert result.statistics.choice_width == 2
    assert bool(result.deadend_states) == (mode == policy.StateMemorization.ALL)


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize("universal", [False, True])
@pytest.mark.parametrize("program_file", ["non_terminating.program", "recursive_calls.program"])
def test_execution_requires_whole_program_structural_termination(
    kind: Literal["ground", "lifted"], universal: bool, program_file: str
) -> None:
    context, domain = _task_context(kind)
    program = parse_program(
        read_fixture(f"kr/policy/dl/{program_file}"),
        domain,
        context.domain_context.policy_repository,
    )
    options = _options(kind)
    options.universal = universal
    options.max_time = timedelta(0)
    with pytest.raises(ValueError, match=r"^policy find_solution requires a structurally terminating program\.$"):
        _find_solution(context, program, options)


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize("universal", [False, True])
@pytest.mark.parametrize("mode", [policy.StateMemorization.ALL, policy.StateMemorization.NONE, policy.StateMemorization.CHOICE])
def test_throw_on_cycle_replaces_the_termination_precondition(
    kind: Literal["ground", "lifted"], universal: bool, mode: policy.StateMemorization
) -> None:
    context, domain = _task_context(kind)
    program = parse_program(
        read_fixture("kr/policy/dl/non_terminating.program"), domain, context.domain_context.policy_repository
    )
    options = _options(kind)
    options.universal = universal
    options.state_memorization = mode
    options.throw_on_cycle = True
    with pytest.raises(RuntimeError, match=r"^policy find_solution reached a state on its current path: the program has a cycle\.$"):
        _find_solution(context, program, options)


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize("universal", [False, True])
@pytest.mark.parametrize("initial_goal_satisfied", [False, True])
def test_initial_goal_classifier_and_zero_time_results(
    tmp_path: Path,
    kind: Literal["ground", "lifted"],
    universal: bool,
    initial_goal_satisfied: bool,
) -> None:
    directory = FIXTURE_ROOT / "kr/policy/choose"
    # Grounding rejects false static goals; exercise that case directly only in lifted mode.
    goal = "(at goal)" if kind == "ground" else "(and (at start) (bad start))"
    if initial_goal_satisfied:
        goal = "(at start)"
    task_path = tmp_path / "task.pddl"
    task_path.write_text(read_fixture("kr/policy/choose/task.pddl").replace("(:goal (at goal))", f"(:goal {goal})"))
    parser = Parser(directory / "domain.pddl", ParserOptions())
    task = lifted.Task(parser.parse_task(task_path, ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    if kind == "ground":
        context = GroundTaskContext(
            domain,
            GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution),
        )
    else:
        context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
    program = parse_program(
        read_fixture("kr/policy/execution/empty.program"),
        parser.domain(),
        domain.policy_repository,
    )
    options = _options(kind)
    options.universal = universal
    options.classifier = parse_classifier(
        read_fixture("kr/classifier/always.classifier"),
        parser.domain(),
        domain.policy_repository,
    )
    result = _find_solution(context, program, options)
    assert result.status == (ProofStatus.SUCCESS if initial_goal_satisfied else ProofStatus.FAILURE)
    assert result.deadend_states == ([] if initial_goal_satisfied else [0])
    if initial_goal_satisfied and not universal:
        assert result.plan is not None
        assert result.plan.empty()
        start = result.plan.start_node()
        initial = initial_node(context)
        if isinstance(start, ground.NodeBuilderView | ground.OwnedNodeBuilderView):
            assert isinstance(initial, ground.OwnedNodeBuilderView)
            start_state = start.state()
            assert isinstance(start_state, ground.StateBuilderView)
            assert start_state.pack() == initial.state().unpack().pack()
        else:
            assert isinstance(initial, lifted.OwnedNodeBuilderView)
            start_state = start.state()
            assert isinstance(start_state, lifted.StateBuilderView)
            assert start_state.pack() == initial.state().unpack().pack()
        assert start.metric() == initial.metric()
    else:
        assert result.plan is None

    options.max_time = timedelta(0)
    expired = _find_solution(context, program, options)
    assert expired.status == ProofStatus.OUT_OF_TIME
    assert expired.plan is None
    assert expired.deadend_states == []
    for proof in (result, expired):
        assert proof.statistics.num_expanded == 0
        assert proof.statistics.num_generated == 0
        assert proof.statistics.choice_depth == 0
        assert proof.statistics.choice_width == 0
        assert proof.open_states == []
        assert proof.graph.num_vertices == 1
        assert proof.graph.num_edges == 0
        label = proof.graph.vertex_value(0)
        assert label.is_initial
        assert label.is_goal == initial_goal_satisfied
        assert label.is_unsolvable == (not initial_goal_satisfied)


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize("universal", [False, True])
@pytest.mark.parametrize("mode", [policy.StateMemorization.NONE, policy.StateMemorization.CHOICE, policy.StateMemorization.ALL])
def test_choose_search_statistics_count_choice_depth_and_width(
    kind: Literal["ground", "lifted"],
    universal: bool,
    mode: policy.StateMemorization,
) -> None:
    assert policy.ProgramSearchStatistics().choice_width == 0
    directory = FIXTURE_ROOT / "kr/policy/choose"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    task = lifted.Task(parser.parse_task(directory / "task.pddl", ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    if kind == "ground":
        context = GroundTaskContext(
            domain,
            GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution),
        )
    else:
        context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
    options = _options(kind)
    program = parse_program(
        """(:program (:entry search)
          (:module (:symbol search) (:arguments) (:registers (:concept selected))
            (:entry m0) (:memory m0 m1 m2 m3)
            (:features
              (:concept (:symbol candidates) (:expression (c_atomic_state "candidate")))
              (:concept (:symbol here) (:expression (c_atomic_state "at")))
              (:concept (:symbol goal) (:expression (c_atomic_goal "at" true)))
              (:concept (:symbol target) (:expression (c_register selected))))
            (:rules
              (:rule (:symbol select) (:expression (:source-memory m0) (:target-memory m1)
                (:choose (:conditions) (:concept candidates) (:register (:concept selected)))))
              (:rule (:symbol move-selected) (:expression (:source-memory m1) (:target-memory m2)
                (:do (:conditions) (:action "move") (:arguments here target) (:effects))))
              (:rule (:symbol finish) (:expression (:source-memory m2) (:target-memory m3)
                (:do (:conditions) (:action "move") (:arguments here goal) (:effects)))))))""",
        parser.domain(),
        context.domain_context.policy_repository,
    )
    options.universal = universal
    options.state_memorization = mode
    result = _find_solution(context, program, options)
    assert result.is_successful()
    assert isinstance(result.statistics, policy.ProgramSearchStatistics)
    assert result.statistics.num_expanded == 5
    assert result.statistics.num_generated == 5
    assert result.statistics.choice_depth == 1
    assert result.statistics.choice_width == 2


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize("universal", [False, True])
@pytest.mark.parametrize(
    "case",
    [
        OrderCase("(:order (min score))", 3, 1, 2),
        OrderCase("(:order (max score))", 5, 1, 2),
        OrderCase("(:order (min infinite_score))", 3, 1, 2),
        OrderCase("(:order (max infinite_score))", 5, 1, 2),
        OrderCase("(:order (min bad_flag) (max score))", 3, 1, 2),
        OrderCase("(:order)", 5, 1, 2),
        OrderCase("(:order (min zero))", 5, 1, 2),
        OrderCase("(:effects (negative bad_flag)) (:order (max score))", 3, 0, 1),
    ],
    ids=lambda case: f"{case.order}-{case.expected}-{case.depth}-{case.width}",
)
@pytest.mark.parametrize("category", ["concept", "role"])
def test_choose_order_scores_bound_candidates(
    kind: Literal["ground", "lifted"], universal: bool, case: OrderCase, category: str
) -> None:
    directory = FIXTURE_ROOT / "kr/policy/choose"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    task = lifted.Task(parser.parse_task(directory / "task.pddl", ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    if kind == "ground":
        context = GroundTaskContext(
            domain,
            GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution),
        )
    else:
        context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
    options = _options(kind)
    candidates = '(c_atomic_state "candidate")'
    target = "(c_register selected)"
    if category == "role":
        candidates = f"(r_identity {candidates})"
        target = "(c_some (r_register selected) (c_top))"
    bad_count = f'(n_count (c_and {target} (c_atomic_state "bad")))'
    program = parse_program(
        f"""(:program (:entry search)
          (:module (:symbol search) (:arguments) (:registers (:{category} selected))
            (:entry m0) (:memory m0 m1 m2 m3)
            (:features
              (:{category} (:symbol candidates) (:expression {candidates}))
              (:concept (:symbol here) (:expression (c_atomic_state "at")))
              (:concept (:symbol goal) (:expression (c_atomic_goal "at" true)))
              (:concept (:symbol target) (:expression {target}))
              (:numerical (:symbol zero) (:expression (n_const 0)))
              (:boolean (:symbol bad_flag) (:expression (b_nonempty (c_and {target} (c_atomic_state "bad")))))
              (:numerical (:symbol infinite_score) (:expression (n_div (n_const 1) (n_sub (n_const 1) {bad_count}))))
              (:numerical (:symbol score)
                (:expression (n_add (n_count (c_and {target} (c_atomic_state "bad"))) (n_const 0)))))
            (:rules
              (:rule (:symbol select) (:expression (:source-memory m0) (:target-memory m1)
                (:choose (:conditions) (:{category} candidates) (:register (:{category} selected)) {case.order})))
              (:rule (:symbol move-selected) (:expression (:source-memory m1) (:target-memory m2)
                (:do (:conditions) (:action "move") (:arguments here target) (:effects))))
              (:rule (:symbol finish) (:expression (:source-memory m2) (:target-memory m3)
                (:do (:conditions) (:action "move") (:arguments here goal) (:effects)))))))""",
        parser.domain(),
        context.domain_context.policy_repository,
    )
    options.universal = universal
    result = _find_solution(context, program, options)
    assert result.is_successful()
    assert isinstance(result.statistics, policy.ProgramSearchStatistics)
    assert result.statistics.num_expanded == case.expected
    assert result.statistics.num_generated == case.expected
    assert result.statistics.choice_depth == case.depth
    assert result.statistics.choice_width == case.width


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_policy_arithmetic_values_and_round_trip(kind: Literal["ground", "lifted"]) -> None:
    cases = [
        ("(n_const 7)", 7),
        ("(n_add (n_const 4) (n_const 5))", 9),
        ("(n_sub (n_const 2) (n_const 5))", 0),
        ("(n_mul (n_const 4) (n_const 5))", 20),
        ("(n_div (n_const 9) (n_const 2))", 4),
        ("(n_min (n_const 4) (n_const 5))", 4),
        ("(n_max (n_const 4) (n_const 5))", 5),
        ("(n_mul (n_const 0) (n_div (n_const 1) (n_const 0)))", 0),
        ("(n_div (n_const 9) (n_div (n_const 1) (n_const 0)))", 0),
    ]
    task_context, domain = _task_context(kind)
    features = "\n".join(
        f"(:numerical (:symbol f{i}) (:expression {expression}))" for i, (expression, _) in enumerate(cases)
    )
    source = (
        "(:program (:entry root) (:module (:symbol root) (:arguments) (:registers) (:entry m) (:memory m)"
        f" (:features {features}) (:rules)))"
    )
    repository = task_context.domain_context.policy_repository
    program = parse_program(source, domain, repository)
    assert str(parse_program(str(program), domain, repository)) == str(program)
    expander = make_expander(task_context, program)
    state = initial_program_state(expander, initial_node(task_context).state().unpack())
    context = make_state_context(make_environment(task_context, program), state)
    values = {f.variant().symbol(): policy.evaluate(f, context).value() for f in program.entry_mod().numerical_features()}
    assert values == {f"f{i}": expected for i, (_, expected) in enumerate(cases)}
