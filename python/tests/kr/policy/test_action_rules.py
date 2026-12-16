# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import gc
from collections.abc import Callable, Iterable
from pathlib import Path
from typing import TypeAlias, TypeVar

import pytest
from policy_execution_utils import (
    EvaluationEnvironment,
    ExecutionStep,
    Expander,
    ProgramState,
    TaskContext,
    collect_steps,
    initial_node,
    initial_program_state,
    make_state_context,
    make_environment,
    make_expander,
)
from fixture_utils import FIXTURE_ROOT
from planning_utils import planning_module
from pypddl.formalism import ParserOptions
from pytyr.formalism import Object, Parser, PlanningDomain, RowActionVariantLifted, RowActionVariantLiftedBuilderView
from pytyr.planning import ground, lifted
from pyyggdrasil import formalism
from pyyggdrasil.execution import ExecutionContext
from pyyggdrasil.formalism import ObjectIndex
from pyyggdrasil.serialization import Dictionaries
from relation_utils import intern, rename, values

from pyrunir.datasets import GroundTaskSearchContext, LiftedTaskSearchContext
from pyrunir.kr import ArityMismatchError, DomainContext, GroundTaskContext, LiftedTaskContext, UndefinedSymbolError
from pyrunir.kr import features
from pyrunir.kr import policy
from pyrunir.kr.relational import adaptors

# A planning successor: a successor's labeled node, or a step's packed one.
Successor: TypeAlias = (
    ground.deterministic.OwnedSuccessorBuilderView
    | lifted.deterministic.OwnedSuccessorBuilderView
    | ground.deterministic.SuccessorBuilderView
    | lifted.deterministic.SuccessorBuilderView
)
T = TypeVar("T")

QUERY = '(q_join (q_atomic_state "at" (from)) (q_atomic_state "edge" (from to)))'


def _program(query: str = QUERY, effects: str = "(unchanged count)") -> str:
    return f"""(:program (:entry root)
      (:module (:symbol root) (:arguments) (:registers)
        (:entry m0) (:memory m0)
        (:features
          (:relation (:symbol selected) (:expression {query}))
          (:relation (:symbol edges) (:expression (q_atomic_state "edge" (from to))))
          (:relation (:symbol reversed) (:expression (q_project (to from) {QUERY})))
          (:relation (:symbol truth) (:expression (q_project () (q_atomic_state "at" (from)))))
          (:relation (:symbol empty) (:expression
            (q_project () (q_difference (q_atomic_state "at" (from)) (q_atomic_state "at" (from))))))
          (:numerical (:symbol count) (:expression (n_count (c_atomic_state "at")))))
        (:rules (:rule (:symbol move-selected) (:expression
          (:source-memory m0) (:target-memory m0)
          (:action (:conditions) (:action "move") (:relation selected) (:effects {effects})))))))"""


def _context(kind: str) -> tuple[TaskContext, PlanningDomain]:
    directory = FIXTURE_ROOT / "kr/policy/choose"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    task = lifted.Task(parser.parse_task(directory / "task.pddl", ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    context: TaskContext
    if kind == "ground":
        context = GroundTaskContext(
            domain, GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution)
        )
    else:
        context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
    return context, parser.domain()


def _matching_rule(expander: Expander, state: ProgramState, successor: Successor) -> policy.RuleVariant | None:
    if isinstance(expander, policy.GroundSuccessorExpander):
        assert isinstance(state, policy.ProgramStateGround)
        assert isinstance(
            successor,
            ground.deterministic.OwnedSuccessorBuilderView | ground.deterministic.SuccessorBuilderView,
        )
        return expander.matching_rule(state, successor)
    assert isinstance(state, policy.ProgramStateLifted)
    assert isinstance(
        successor, lifted.deterministic.OwnedSuccessorBuilderView | lifted.deterministic.SuccessorBuilderView
    )
    return expander.matching_rule(state, successor)


def _apply(expander: Expander, state: ProgramState, rule: policy.RuleVariant, successor: Successor) -> ExecutionStep | None:
    if isinstance(expander, policy.GroundSuccessorExpander):
        assert isinstance(state, policy.ProgramStateGround)
        assert isinstance(
            successor,
            ground.deterministic.OwnedSuccessorBuilderView | ground.deterministic.SuccessorBuilderView,
        )
        return expander.apply(state, rule, successor)
    assert isinstance(state, policy.ProgramStateLifted)
    assert isinstance(
        successor, lifted.deterministic.OwnedSuccessorBuilderView | lifted.deterministic.SuccessorBuilderView
    )
    return expander.apply(state, rule, successor)


def _labeled_successors(
    task_context: TaskContext,
) -> list[ground.deterministic.OwnedSuccessorBuilderView] | list[lifted.deterministic.OwnedSuccessorBuilderView]:
    """Return the planning successors of the task's initial node."""
    search = task_context.search_context
    if isinstance(search, GroundTaskSearchContext):
        node = search.state_repository.initial_node(search.axiom_evaluator)
        return (
            planning_module(search)
            .deterministic.Environment(search.successor_generator, search.state_repository, search.axiom_evaluator)
            .successors(node)
        )
    node = search.state_repository.initial_node(search.axiom_evaluator)
    return (
        planning_module(search)
        .deterministic.Environment(search.successor_generator, search.state_repository, search.axiom_evaluator)
        .successors(node)
    )


def _solve(task_context: TaskContext, program: policy.Program) -> bool:
    if isinstance(task_context, GroundTaskContext):
        return policy.find_ground_solution(task_context, program, policy.GroundProgramSearchOptions()).is_successful()
    return policy.find_lifted_solution(task_context, program, policy.LiftedProgramSearchOptions()).is_successful()


def _same_state(left: ProgramState, right: ProgramState) -> bool:
    if isinstance(left, policy.ProgramStateGround):
        assert isinstance(right, policy.ProgramStateGround)
        return left == right
    assert isinstance(right, policy.ProgramStateLifted)
    return left == right


def _same_planning_state(left: ProgramState, right: ProgramState) -> bool:
    if isinstance(left, policy.ProgramStateGround):
        assert isinstance(right, policy.ProgramStateGround)
        return left.state() == right.state()
    assert isinstance(right, policy.ProgramStateLifted)
    return left.state() == right.state()


def _successor(step: ExecutionStep) -> Successor:
    successor = step.planning_successor
    assert successor is not None
    return successor


def _rule(step: ExecutionStep) -> policy.RuleVariant:
    rule = step.rule
    assert rule is not None
    return rule


def _action(step: ExecutionStep) -> RowActionVariantLifted:
    transition = step.state_transition
    assert transition is not None
    return transition.action


def _ints(row: Iterable[object]) -> tuple[int, ...]:
    values: list[int] = []
    for value in row:
        assert isinstance(value, int)
        values.append(value)
    return tuple(values)


def _register_value(task_context: TaskContext, state: ProgramState) -> int:
    """The object a register of arity 1 holds."""
    relation = state.module_state().registers().values()[0]
    ((value,),) = task_context.description_logic_denotation_repository.tuples(relation)
    return int(value.index())


def _runtime(
    kind: str, source: str | None = None
) -> tuple[TaskContext, policy.Program, Expander, ProgramState, EvaluationEnvironment]:
    task_context, domain = _context(kind)
    program = policy.parse_program(source or _program(), domain, task_context.domain_context.policy_repository)
    expander = make_expander(task_context, program)
    state = initial_program_state(expander, initial_node(task_context).state().unpack())
    environment = make_environment(task_context, program)
    return task_context, program, expander, state, environment


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_expander_rejects_foreign_states_programs_and_candidates(kind: str) -> None:
    task_context, domain = _context(kind)
    repository = task_context.domain_context.policy_repository
    program = policy.parse_program(_program(), domain, repository)
    expander = make_expander(task_context, program)
    planning_state = initial_node(task_context).state().unpack()
    state = initial_program_state(expander, planning_state)
    step = collect_steps(expander, state)[0]
    successor = _successor(step)
    rule = _rule(step)
    _foreign_context, foreign_program, foreign_expander, foreign_state, _foreign_environment = _runtime(kind)
    other_program = policy.parse_program(_program(effects=""), domain, repository)
    other_expander = make_expander(task_context, other_program)
    other_state = initial_program_state(other_expander, planning_state)

    with pytest.raises(ValueError, match="domain context repository"):
        make_expander(task_context, foreign_program)
    with pytest.raises(ValueError, match="selected task's state repository"):
        initial_program_state(expander, foreign_state.state().unpack())
    for wrong_state, message in ((foreign_state, "selected task"), (other_state, "prepared program")):
        statistics = policy.ProgramSearchStatistics()
        with pytest.raises(ValueError, match=message):
            collect_steps(expander, wrong_state, statistics)
        assert statistics.num_generated == statistics.num_expanded == statistics.num_backtracks == 0
        with pytest.raises(ValueError, match=message):
            _matching_rule(expander, wrong_state, successor)
        with pytest.raises(ValueError, match=message):
            _apply(expander, wrong_state, rule, successor)

    foreign_successor = _successor(collect_steps(foreign_expander, foreign_state)[0])
    with pytest.raises(ValueError, match="selected task's state repository"):
        _matching_rule(expander, state, foreign_successor)
    with pytest.raises(ValueError, match="selected task's state repository"):
        _apply(expander, state, rule, foreign_successor)


def test_action_and_feature_bindings_round_trip_and_serialize() -> None:
    task_context, domain = _context("lifted")
    repository = task_context.domain_context.policy_repository
    program = policy.parse_program(_program(), domain, repository)
    module = program.entry_mod()
    feature = module.relation_features()[0]
    variant = module.memory_transitions()[0][0]
    rule = variant.variant()
    assert isinstance(feature, features.FeatureRelation)
    assert isinstance(feature.variant(), adaptors.RelationalFeatureRelation)
    assert isinstance(rule, policy.RuleAction)
    assert rule.feature() == feature
    assert rule.action_name() == "move"
    assert [column.name() for column in feature.variant().query().variant().columns()] == [
        "from",
        "to",
    ]
    assert feature.syntactic_complexity() > 0
    assert str(policy.parse_program(str(program), domain, repository)) == str(program)

    concrete = adaptors.RelationalFeatureRelationData()
    concrete.query = feature.variant().query().index()
    assert repository.features_repository().insert(concrete)[0] == feature.variant()
    wrapped = features.FeatureRelationData()
    wrapped.variant = feature.variant().index()
    wrapped.symbol = feature.symbol()
    assert repository.features_repository().insert(wrapped)[0] == feature
    data = policy.RuleActionData()
    data.source = rule.source().index()
    data.target = rule.target().index()
    data.conditions = [condition.index() for condition in rule.conditions()]
    data.effects = [effect.index() for effect in rule.effects()]
    data.action_name = rule.action_name()
    data.feature = feature.index()
    assert repository.insert(data)[0] == rule
    module_data = policy.ModuleData()
    module_data.relation_features = [feature.index()]
    assert module_data.relation_features == [feature.index()]

    dictionaries = Dictionaries()
    dictionaries.register_table(policy.RuleVariant, "rules", "r")
    dictionaries.register_table(policy.RuleAction, "actions", "a", fields=("action_name", "feature"))
    dictionaries.register_table(
        features.FeatureRelation,
        "queries",
        "q",
        project=lambda value: {
            "symbol": value.symbol(),
            "expression": str(value.variant().query()),
        },
    )
    assert dictionaries.serialize(variant) == "r0"
    assert dictionaries.table(policy.RuleAction) == [{"action_name": "move", "feature": "q0"}]
    assert dictionaries.table(features.FeatureRelation) == [{"symbol": "selected", "expression": QUERY}]


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_query_relation_preserves_rows_column_order_nullary_truth_and_lifetimes(kind: str) -> None:
    task_context, program, expander, state, environment = _runtime(kind)
    features = {feature.symbol(): feature for feature in program.entry_mod().relation_features()}

    state_context = make_state_context(task_context, environment, state)
    relation = policy.evaluate(features["selected"], state_context)
    assert isinstance(relation, formalism.RelationSchemaBuilderView)
    assert len(relation.rows()) == 2
    assert relation.arity() == 2
    assert len(relation.columns()) == 2
    assert relation == policy.evaluate(features["selected"], state_context)
    assert len({relation, policy.evaluate(features["selected"], state_context)}) == 1
    assert all(isinstance(row, formalism.RowSchemaBuilderView) and len(row.values()) == 2 for row in relation.rows())
    rows = {_ints(values(row)) for row in relation.rows()}
    objects = task_context.description_logic_denotation_repository
    assert all(isinstance(objects.object(ObjectIndex(value)), Object) for row in rows for value in row)
    assert {tuple(objects.object(ObjectIndex(value)).name() for value in row) for row in rows} == {
        ("start", "bad"),
        ("start", "good"),
    }
    assert relation.rows()[-1] == relation.row(len(relation.rows()) - 1)
    with pytest.raises(IndexError):
        relation.row(len(relation.rows()))
    with pytest.raises(IndexError):
        relation.row(0).get(relation.arity())
    assert {values(row) for row in policy.evaluate(features["reversed"], state_context).rows()} == {
        (target, source) for source, target in rows
    }
    truth = policy.evaluate(features["truth"], state_context)
    empty = policy.evaluate(features["empty"], state_context)
    assert truth.arity() == empty.arity() == 0
    assert [values(row) for row in truth.rows()] == [()]
    assert not empty.rows()
    assert {values(row) for row in policy.evaluate(features["selected"], state_context).rows()} == rows
    assert {values(row) for row in relation.rows()} == rows

    steps = collect_steps(expander, state)
    assert len(steps) == 2
    assert rows == {tuple(_action(step).values()) for step in steps}
    for step in steps:
        rule = _rule(step)
        assert isinstance(rule.variant(), policy.RuleAction)
        successor = _successor(step)
        assert _matching_rule(expander, state, successor) == rule
        applied = _apply(expander, state, rule, successor)
        assert applied is not None
        assert _same_state(applied.target, step.target)
        del step, rule, successor, applied
    good_step = next(step for step in steps if _action(step).resolve_objects()[1].name() == "good")
    del relation, truth, empty
    state = good_step.target
    environment.reset_source()
    state_context = make_state_context(task_context, environment, state)
    relation = policy.evaluate(features["selected"], state_context)
    assert len(relation.rows()) == 1
    new_rows = {values(row) for row in relation.rows()}
    row = relation.row(0)
    iterated_row = relation.rows()[0]
    expected_row = values(row)
    del (
        steps,
        good_step,
        features,
        environment,
        state_context,
        state,
        expander,
        program,
        task_context,
        objects,
    )
    gc.collect()
    assert {values(value) for value in relation.rows()} == new_rows
    del relation
    gc.collect()
    assert values(row) == values(iterated_row) == expected_row


def _retained(
    kind: str, project: Callable[[formalism.RelationSchema, formalism.RelationRepository], T]
) -> tuple[T, tuple[object, ...]]:
    """Project the first query relation of a fresh runtime, interned, and drop every other owner."""
    task_context, program, _expander, state, environment = _runtime(kind)
    repository = task_context.description_logic_denotation_repository
    feature = program.entry_mod().relation_features()[0]
    relation = intern(repository.relation_repository(), policy.evaluate(feature, make_state_context(task_context, environment, state)))[0]
    expected = values(relation.row(0))
    return project(relation, repository.relation_repository()), expected


def _renamed(relation: formalism.RelationSchema, relations: formalism.RelationRepository) -> formalism.RelationSchema:
    labels = [column.label for column in relation.columns()][::-1]
    renamed = rename(relations, relation, labels)
    assert isinstance(renamed, formalism.RelationSchema)
    assert [column.label for column in renamed.columns()] == labels
    return renamed


@pytest.mark.parametrize("kind", ["ground", "lifted"])
@pytest.mark.parametrize("access", ["object", "row_iterator", "query_iterator", "renamed"])
def test_query_objects_iterators_and_renames_retain_owners(kind: str, access: str) -> None:
    if access == "object":
        object_, expected = _retained(kind, lambda relation, _: relation.row(0).get(0))
        gc.collect()
    elif access == "row_iterator":
        held_row, expected = _retained(kind, lambda relation, _: relation.row(0))
        gc.collect()
        object_ = held_row.get(0)
        del held_row
    elif access == "query_iterator":
        rows, expected = _retained(kind, lambda relation, _: iter(relation.rows()))
        gc.collect()
        row = next(rows)
        assert values(row) == expected
        object_ = row.get(0)
        del row, rows
    else:
        renamed, expected = _retained(kind, _renamed)
        gc.collect()
        row = renamed.row(0)
        assert values(row) == expected
        object_ = row.get(0)
        del row, renamed
    gc.collect()
    assert isinstance(object_, ObjectIndex)
    assert int(object_) == expected[0]


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_action_effects_filter_transitions(kind: str) -> None:
    task_context, program, expander, state, _environment = _runtime(kind, _program(effects="(decreases count)"))
    assert [step.status for step in collect_steps(expander, state)] == ["no_applicable_action"]
    assert not _solve(task_context, program)


@pytest.mark.parametrize("query", ['(q_atomic_state "at" (from))', '(q_project () (q_atomic_state "at" (from)))'])
def test_action_parser_rejects_incomplete_binding_schema(query: str) -> None:
    task_context, domain = _context("lifted")
    with pytest.raises(ArityMismatchError):
        policy.parse_program(_program(query=query), domain, task_context.domain_context.policy_repository)


def test_action_parser_rejects_undefined_feature() -> None:
    task_context, domain = _context("lifted")
    with pytest.raises(UndefinedSymbolError):
        policy.parse_program(
            _program().replace("(:relation selected)", "(:relation missing)"),
            domain,
            task_context.domain_context.policy_repository,
        )


@pytest.mark.parametrize("preprocessing", [False, True])
def test_action_structural_counterexample_retains_query_rule(preprocessing: bool) -> None:
    task_context, domain = _context("lifted")
    program = policy.parse_program(_program(), domain, task_context.domain_context.policy_repository)
    result = policy.structural_termination(program.entry_mod(), use_incomplete_preprocessing=preprocessing)
    assert not result.is_terminating()
    sieve_result = result.sieve_result
    assert sieve_result is not None
    graph = sieve_result.counterexample
    rule = sieve_result.surviving_rules[0]
    del result, sieve_result, program  # Rule views keep the existing caller-owned repository contract.
    gc.collect()
    variant = rule.variant()
    assert isinstance(variant, policy.RuleAction)
    assert variant.feature().symbol() == "selected"
    assert all(isinstance(graph.edge_value(index).variant(), policy.RuleAction) for index in range(graph.num_edges))


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_action_rejects_visited_inapplicable_query_tuple(kind: str) -> None:
    _task_context, _program_value, expander, state, _environment = _runtime(
        kind,
        _program(query='(q_atomic_state "edge" (from to))'),
    )
    with pytest.raises(RuntimeError, match="offered action is not applicable"):
        collect_steps(expander, state)


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_static_query_role_closure_query_composition(kind: str) -> None:
    closure = '(q_input (from to) (r_transitive_closure (q_project (from to) (q_atomic_state "edge" (from to)))))'
    task_context, program, expander, state, environment = _runtime(kind, _program(query=closure))
    features = {feature.symbol(): feature for feature in program.entry_mod().relation_features()}

    state_context = make_state_context(task_context, environment, state)
    edges = {values(row) for row in policy.evaluate(features["edges"], state_context).rows()}
    rows = {values(row) for row in policy.evaluate(features["selected"], state_context).rows()}
    assert len(edges) == 3
    assert len(rows) == 4
    assert rows == edges | {(source, target) for source, middle in edges for other, target in edges if middle == other}
    successor = _labeled_successors(task_context)[0]
    rule = _matching_rule(expander, state, successor)
    assert rule is not None
    step = _apply(expander, state, rule, successor)
    assert step is not None
    state = step.target
    environment.reset_source()
    state_context = make_state_context(task_context, environment, state)
    assert {values(row) for row in policy.evaluate(features["selected"], state_context).rows()} == rows


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_relation_features_follow_module_arguments_and_registers_in_the_same_state(kind: str) -> None:
    source = """(:program (:entry root)
      (:module (:symbol root) (:arguments) (:registers)
        (:entry m0) (:memory m0 m1)
        (:features (:relation (:symbol candidates) (:expression (c_atomic_state "candidate"))))
        (:rules (:rule (:symbol enter) (:expression
          (:source-memory m0) (:target-memory m1)
          (:call (:conditions) (:callee child) (:arguments candidates) (:effects))))))
      (:module (:symbol child) (:arguments (:relation X 1)) (:registers (:relation selected 1))
        (:entry m0) (:memory m0 m1)
        (:features
          (:relation (:symbol candidates) (:expression (argument X)))
          (:relation (:symbol argument) (:expression (q_input (choice) (argument X))))
          (:relation (:symbol register) (:expression (q_input (choice) (register selected))))
          (:relation (:symbol intersection) (:expression
            (q_join (q_input (choice) (argument X)) (q_input (choice) (register selected))))))
        (:rules (:rule (:symbol bind) (:expression
          (:source-memory m0) (:target-memory m1)
          (:load (:conditions) (:relation candidates) (:register selected)))))))"""
    task_context, _program_value, expander, initial, environment = _runtime(kind, source)
    child = collect_steps(expander, initial)[0].target
    choices = [step.target for step in collect_steps(expander, child)]
    assert len(choices) == 2
    assert _same_planning_state(choices[0], choices[1])
    assert _same_planning_state(choices[1], initial)
    features = {feature.symbol(): feature for feature in child.module_state().mod().relation_features()}
    expected = [((_register_value(task_context, state),),) for state in choices]
    all_candidates = {row for selected in expected for row in selected}
    assert expected[0] != expected[1]

    snapshots: list[tuple[tuple[int, ...], ...]] = []
    for position in (0, 1, 0):
        state = choices[position]
        environment.reset_source()
        state_context = make_state_context(task_context, environment, state)
        assert {values(row) for row in policy.evaluate(features["argument"], state_context).rows()} == all_candidates
        selected = policy.evaluate(features["register"], state_context)
        assert tuple(values(row) for row in selected.rows()) == expected[position]
        intersection = policy.evaluate(features["intersection"], state_context)
        assert tuple(values(row) for row in intersection.rows()) == expected[position]
        snapshots.append(tuple(_ints(values(row)) for row in selected.rows()))
        del selected, intersection
    expected_indices = [tuple(_ints(row) for row in rows) for rows in expected]
    assert snapshots == [expected_indices[0], expected_indices[1], expected_indices[0]]


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_action_query_preserves_correlated_parameter_tuples(kind: str, tmp_path: Path) -> None:
    domain_file = tmp_path / "domain.pddl"
    task_file = tmp_path / "task.pddl"
    domain_file.write_text("""(define (domain correlated)
      (:requirements :strips :typing)
      (:types source target)
      (:predicates (allowed ?s - source ?t - target) (linked ?s - source ?t - target))
      (:action connect :parameters (?s - source ?t - target)
        :precondition (and) :effect (linked ?s ?t)))""")
    task_file.write_text("""(define (problem correlated-task) (:domain correlated)
      (:objects a b - source c d - target)
      (:init (allowed a c) (allowed b d))
      (:goal (and (linked a c) (linked a d) (linked b c) (linked b d))))""")
    parser = Parser(domain_file, ParserOptions())
    task = lifted.Task(parser.parse_task(task_file, ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    task_context: TaskContext
    if kind == "ground":
        task_context = GroundTaskContext(
            domain, GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution)
        )
    else:
        task_context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
    program = policy.parse_program(
        """(:program (:entry root)
      (:module (:symbol root) (:arguments) (:registers)
        (:entry m0) (:memory m0 m1)
        (:features (:relation (:symbol pairs) (:expression (q_atomic_state "allowed" (source target)))))
        (:rules (:rule (:symbol connect-pair) (:expression
          (:source-memory m0) (:target-memory m1)
          (:action (:conditions) (:action "connect") (:relation pairs) (:effects)))))))""",
        parser.domain(),
        domain.policy_repository,
    )
    expander = make_expander(task_context, program)
    state = initial_program_state(expander, initial_node(task_context).state().unpack())

    def label(successor: Successor) -> RowActionVariantLifted | RowActionVariantLiftedBuilderView:
        transition = successor.label().variant()
        assert isinstance(transition, ground.ActionTransitionBuilderView | lifted.ActionTransitionBuilderView)
        action = transition.binding()
        # A successor's binding: interned (ground), or a builder of the lifted action binding.
        assert isinstance(action, RowActionVariantLifted | RowActionVariantLiftedBuilderView)
        return action

    def arguments(action: RowActionVariantLifted | RowActionVariantLiftedBuilderView) -> tuple[str, ...]:
        return tuple(object_.name() for object_ in action.resolve_objects())

    broad = _labeled_successors(task_context)
    assert {arguments(label(successor)) for successor in broad} == {
        ("a", "c"),
        ("a", "d"),
        ("b", "c"),
        ("b", "d"),
    }
    allowed = {("a", "c"), ("b", "d")}
    steps = collect_steps(expander, state)
    assert len(steps) == 2
    assert {arguments(_action(step)) for step in steps} == allowed
    rule = program.entry_mod().memory_transitions()[0][0]
    matched: set[tuple[str, ...]] = set()
    applied: set[tuple[str, ...]] = set()
    for successor in broad:
        if _matching_rule(expander, state, successor) is not None:
            matched.add(arguments(label(successor)))
        result = _apply(expander, state, rule, successor)
        if result is not None:
            applied.add(arguments(_action(result)))
    assert matched == applied == allowed


def _load_program(expression: str) -> str:
    return f"""(:program (:entry root)
      (:module (:symbol root) (:arguments) (:registers (:relation r 1))
        (:entry m0) (:memory m0 m1)
        (:features (:relation (:symbol located) (:expression {expression})))
        (:rules (:rule (:symbol load) (:expression
          (:source-memory m0) (:target-memory m1)
          (:load (:conditions) (:relation located) (:register r)))))))"""


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_relation_forms_are_read_alike(kind: str) -> None:
    """A role offers an action rule the rows a query would; a query of arity 1 loads a register as a concept would."""

    def actions(selected: str) -> list[tuple[int, ...]]:
        _task_context, _program_, expander, state, _environment = _runtime(kind, _program(query=selected))
        return sorted(_ints(_action(step).values()) for step in collect_steps(expander, state))

    assert actions(f"(q_project (from to) {QUERY})") == actions(QUERY) != []

    def loaded(expression: str) -> list[int]:
        task_context, _program_, expander, state, _environment = _runtime(kind, _load_program(expression))
        return sorted(_register_value(task_context, step.target) for step in collect_steps(expander, state))

    assert loaded('(q_atomic_state "at" (x))') == loaded('(c_atomic_state "at")') != []
