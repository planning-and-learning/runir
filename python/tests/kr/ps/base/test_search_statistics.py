# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

from datetime import timedelta
from pathlib import Path
from typing import TypeAlias

import pytest
from fixture_utils import read_fixture
from pypddl.formalism import ParserOptions
from pytyr.formalism import Parser, RowActionVariantLifted
from pytyr.planning import ground, lifted
from pyyggdrasil.execution import ExecutionContext

from pyrunir.datasets import GroundTaskSearchContext, LiftedTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, LiftedTaskContext
from pyrunir.kr.ps import ProofStatus, base

TaskContext: TypeAlias = GroundTaskContext | LiftedTaskContext
SearchOptions: TypeAlias = base.GroundSketchSearchOptions | base.LiftedSketchSearchOptions
ProofResults: TypeAlias = base.GroundSketchProofResults | base.LiftedSketchProofResults


def _context(
    tmp_path: Path, kind: str, *, initial_goal: bool = False, action_costs: bool = False
) -> tuple[TaskContext, base.Sketch]:
    """Build a two-action counters task context of the given kind and an any-transition sketch for it."""
    domain_path = tmp_path / "domain.pddl"
    domain_pddl = """(define (domain counters)
      (:requirements :strips)
      (:predicates (start) (done))
      (:action finish-a :parameters () :precondition (start)
        :effect (and (not (start)) (done)))
      (:action finish-b :parameters () :precondition (start)
        :effect (and (not (start)) (done))))"""
    if action_costs:
        domain_pddl = """(define (domain counters)
          (:requirements :strips :action-costs)
          (:predicates (start) (middle) (done))
          (:functions (total-cost) - number)
          (:action advance :parameters () :precondition (start)
            :effect (and (not (start)) (middle) (increase (total-cost) 3)))
          (:action finish :parameters () :precondition (middle)
            :effect (and (not (middle)) (done) (increase (total-cost) 5))))"""
    domain_path.write_text(domain_pddl)
    task_path = tmp_path / "task.pddl"
    initial = "done" if initial_goal else "start"
    initial_cost = "(= (total-cost) 7)" if action_costs else ""
    metric = "(:metric minimize (total-cost))" if action_costs else ""
    task_path.write_text(f"""(define (problem counters-task)
      (:domain counters) (:init ({initial}) {initial_cost}) (:goal (done)) {metric})""")
    parser = Parser(domain_path, ParserOptions())
    task = lifted.Task(parser.parse_task(task_path, ParserOptions()))
    execution = ExecutionContext(1)
    domain = DomainContext(parser.domain())
    if kind == "ground":
        search = GroundTaskSearchContext(task.instantiate_ground_task(execution).task, execution)
        context = GroundTaskContext(domain, search)
    else:
        context = LiftedTaskContext(domain, LiftedTaskSearchContext(task, execution))
    sketch = base.dl.parse_sketch(
        read_fixture("kr/ps/base/executor/any_transition.sketch"),
        parser.domain(),
        domain.base_repository,
    )
    return context, sketch


def _same_state(
    left: ground.State | lifted.State | ground.StateBuilderView | lifted.StateBuilderView,
    right: ground.State | lifted.State,
) -> bool:
    # A plan's node holds its state as a builder: packed, it is the stored state.
    if isinstance(left, ground.StateBuilderView | lifted.StateBuilderView):
        left = left.pack()
    if isinstance(left, ground.State):
        return isinstance(right, ground.State) and left == right
    return isinstance(right, lifted.State) and left == right


def _options(context: TaskContext) -> SearchOptions:
    if isinstance(context, GroundTaskContext):
        return base.GroundSketchSearchOptions()
    return base.LiftedSketchSearchOptions()


def _find_solution(context: TaskContext, sketch: base.Sketch, options: SearchOptions) -> ProofResults:
    if isinstance(context, GroundTaskContext):
        assert isinstance(options, base.GroundSketchSearchOptions)
        return base.find_ground_solution(context, sketch, options)
    assert isinstance(options, base.LiftedSketchSearchOptions)
    return base.find_lifted_solution(context, sketch, options)


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_search_statistics_count_generation_before_filtering_and_deduplication(tmp_path: Path, kind: str) -> None:
    context, sketch = _context(tmp_path, kind)
    options = _options(context)

    greedy = _find_solution(context, sketch, options)
    assert greedy.status == ProofStatus.SUCCESS
    assert isinstance(greedy.statistics, base.SketchSearchStatistics)
    assert greedy.statistics.num_expanded == 1
    assert greedy.statistics.num_generated == 1
    assert greedy.plan is not None
    assert greedy.plan.length() == 1
    step = greedy.plan.successors()[0]
    edge = next(iter(range(greedy.graph.num_edges)))
    source = greedy.graph.vertex_value(greedy.graph.source(edge))
    target = greedy.graph.vertex_value(greedy.graph.target(edge))
    assert _same_state(greedy.plan.start_node().state(), source.state)
    assert _same_state(step.node().state(), target.state)
    variant = step.label().variant()
    assert isinstance(variant, (ground.ActionTransitionBuilderView, lifted.ActionTransitionBuilderView))
    # A plan's successor is labeled by its interned binding, as the graph's edge is.
    binding = variant.binding()
    assert isinstance(binding, RowActionVariantLifted)
    assert binding == greedy.graph.edge_value(edge).action
    assert target.is_goal
    assert greedy.plan.cost() == step.node().metric()

    options.universal = True
    universal = _find_solution(context, sketch, options)
    assert universal.status == ProofStatus.SUCCESS
    assert universal.plan is None
    assert universal.statistics.num_expanded == 1
    assert universal.statistics.num_generated == 2
    assert universal.graph.num_vertices == 2
    actions = [universal.graph.edge_value(edge).action for edge in range(universal.graph.num_edges)]
    assert len(actions) == 2
    assert actions[0] != actions[1]

    empty = base.dl.SketchFactory.create_empty(context.domain_context.base_repository)
    rejected = _find_solution(context, empty, options)
    assert rejected.status == ProofStatus.FAILURE
    assert rejected.plan is None
    assert rejected.statistics.num_expanded == 1
    assert rejected.statistics.num_generated == 2
    assert rejected.graph.num_edges == 0
    assert rejected.deadend_states == []
    assert len(rejected.open_states) == 1
    assert rejected.graph.vertex_value(rejected.open_states[0]).is_initial

    options.max_num_states = 1
    bounded = _find_solution(context, sketch, options)
    assert bounded.status == ProofStatus.OUT_OF_STATES
    assert bounded.plan is None
    assert bounded.statistics.num_expanded == 1
    assert bounded.statistics.num_generated == 1
    assert bounded.deadend_states == []
    assert bounded.open_states == []

    options.max_time = timedelta(0)
    expired = _find_solution(context, sketch, options)
    assert expired.status == ProofStatus.OUT_OF_TIME
    assert expired.plan is None
    assert expired.statistics.num_expanded == 0
    assert expired.statistics.num_generated == 0
    assert expired.deadend_states == []
    assert expired.open_states == []

    # Initial admission precedes the deadline check and must not leave a phantom root.
    options.max_num_states = 0
    unadmitted = _find_solution(context, sketch, options)
    assert unadmitted.status == ProofStatus.OUT_OF_STATES
    assert unadmitted.plan is None
    assert unadmitted.graph.num_vertices == 0
    assert unadmitted.graph.num_edges == 0
    assert unadmitted.statistics.num_expanded == 0
    assert unadmitted.statistics.num_generated == 0
    assert unadmitted.deadend_states == []
    assert unadmitted.open_states == []
    assert unadmitted.cycle == []


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_search_preserves_cumulative_node_metrics(tmp_path: Path, kind: str) -> None:
    context, sketch = _context(tmp_path, kind, action_costs=True)
    options = _options(context)
    result = _find_solution(context, sketch, options)

    assert result.status == ProofStatus.SUCCESS
    assert result.plan is not None
    plan = result.plan
    assert plan.start_node().metric() == 7
    assert [step.node().metric() for step in plan.successors()] == [10, 15]
    assert plan.length() == 2
    assert plan.cost() == 15


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_initial_goal_is_not_expanded(tmp_path: Path, kind: str) -> None:
    context, sketch = _context(tmp_path, kind, initial_goal=True, action_costs=True)
    options = _options(context)
    result = _find_solution(context, sketch, options)
    assert result.status == ProofStatus.SUCCESS
    assert result.statistics.num_expanded == 0
    assert result.statistics.num_generated == 0
    assert result.plan is not None
    assert result.plan.empty()
    assert result.plan.cost() == 0
    assert result.plan.start_node().metric() == 7
    initial = result.graph.vertex_value(next(iter(result.graph.vertices())))
    assert initial.is_initial
    assert initial.is_goal
    assert _same_state(result.plan.start_node().state(), initial.state)

    options.universal = True
    universal = _find_solution(context, sketch, options)
    assert universal.status == ProofStatus.SUCCESS
    assert universal.plan is None
