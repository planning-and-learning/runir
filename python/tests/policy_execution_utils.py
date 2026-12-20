# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Collect callback results for tests that inspect every immediate outcome."""

from collections.abc import Callable
from typing import TypeAlias

from pytyr.planning import ground, lifted

from pyrunir.datasets import GroundTaskSearchContext
from pyrunir.kr import GroundTaskContext, LiftedTaskContext, features, policy

TaskContext: TypeAlias = GroundTaskContext | LiftedTaskContext
Expander: TypeAlias = policy.GroundSuccessorExpander | policy.LiftedSuccessorExpander
ProgramState: TypeAlias = policy.ProgramStateGround | policy.ProgramStateLifted
EvaluationEnvironment: TypeAlias = policy.GroundEvaluationEnvironment | policy.LiftedEvaluationEnvironment
ExecutionStep: TypeAlias = policy.GroundProgramExecutionStep | policy.LiftedProgramExecutionStep
Outcome: TypeAlias = ExecutionStep | policy.Choice
PlanningState: TypeAlias = (
    ground.StateBuilderView | ground.SharedStateBuilderView | lifted.StateBuilderView | lifted.SharedStateBuilderView
)
Context: TypeAlias = features.GroundContext | features.LiftedContext


def initial_node(task_context: TaskContext) -> ground.OwnedNodeBuilderView | lifted.OwnedNodeBuilderView:
    """Return the planning search node of the task's initial state."""
    search = task_context.search_context
    if isinstance(search, GroundTaskSearchContext):
        return search.state_repository.initial_node(search.axiom_evaluator)
    return search.state_repository.initial_node(search.axiom_evaluator)


def make_expander(task_context: TaskContext, program: policy.Program) -> Expander:
    """Return the successor expander of the task context's kind."""
    if isinstance(task_context, GroundTaskContext):
        return policy.GroundSuccessorExpander(task_context, program)
    return policy.LiftedSuccessorExpander(task_context, program)


def make_environment(task_context: TaskContext, program: policy.Program) -> EvaluationEnvironment:
    """Return the evaluation environment of the task context's kind."""
    if isinstance(task_context, GroundTaskContext):
        return policy.GroundEvaluationEnvironment(task_context, program)
    return policy.LiftedEvaluationEnvironment(task_context, program)


def initial_program_state(expander: Expander, state: PlanningState) -> ProgramState:
    """Return the program state that starts `expander`'s program in the planning `state` of the same kind."""
    if isinstance(expander, policy.GroundSuccessorExpander):
        if isinstance(state, ground.SharedStateBuilderView):
            state = ground.StateBuilderView(state)
        assert isinstance(state, ground.StateBuilderView)
        return expander.initial_state(state)
    if isinstance(state, lifted.SharedStateBuilderView):
        state = lifted.StateBuilderView(state)
    assert isinstance(state, lifted.StateBuilderView)
    return expander.initial_state(state)


def make_state_context(task_context: TaskContext, environment: EvaluationEnvironment, state: ProgramState) -> Context:
    """Return the evaluation context of `state` of `task_context` in `environment`."""
    if isinstance(environment, policy.GroundEvaluationEnvironment):
        assert isinstance(task_context, GroundTaskContext)
        assert isinstance(state, policy.ProgramStateGround)
        return environment.make_state_context(task_context, state)
    assert isinstance(task_context, LiftedTaskContext)
    assert isinstance(state, policy.ProgramStateLifted)
    return environment.make_state_context(task_context, state)


def same_planning_state(left: ProgramState, right: ProgramState) -> bool:
    """Whether `left` and `right`, program states of the same kind, are in the same planning state."""
    if isinstance(left, policy.ProgramStateGround):
        assert isinstance(right, policy.ProgramStateGround)
        return left.state() == right.state()
    assert isinstance(right, policy.ProgramStateLifted)
    return left.state() == right.state()


def for_each_successor(
    expander: Expander,
    state: ProgramState,
    statistics: policy.ProgramSearchStatistics,
    emit: Callable[[Outcome], bool],
) -> bool:
    """Emit every immediate outcome of `state`, never stopping early."""
    if isinstance(expander, policy.GroundSuccessorExpander):
        assert isinstance(state, policy.ProgramStateGround)
        return expander.for_each_successor(state, statistics, emit, lambda: False)
    assert isinstance(state, policy.ProgramStateLifted)
    return expander.for_each_successor(state, statistics, emit, lambda: False)


def apply_choice(
    expander: Expander,
    state: ProgramState,
    choice: policy.Choice,
    statistics: policy.ProgramSearchStatistics,
) -> ExecutionStep:
    """Apply the current binding of `choice` to `state`."""
    if isinstance(expander, policy.GroundSuccessorExpander):
        assert isinstance(state, policy.ProgramStateGround)
        return expander.apply_choice(state, choice, statistics)
    assert isinstance(state, policy.ProgramStateLifted)
    return expander.apply_choice(state, choice, statistics)


def collect_steps(
    expander: Expander, state: ProgramState, statistics: policy.ProgramSearchStatistics | None = None
) -> list[ExecutionStep]:
    """Expand ``state`` and return every immediate step, applying each binding of every emitted choice."""
    if statistics is None:
        statistics = policy.ProgramSearchStatistics()
    outcomes: list[Outcome] = []

    def emit(outcome: Outcome) -> bool:
        outcomes.append(outcome)
        return True

    assert for_each_successor(expander, state, statistics, emit)
    steps: list[ExecutionStep] = []
    for outcome in outcomes:
        if isinstance(outcome, policy.Choice):
            if outcome.exhausted():
                steps.append(apply_choice(expander, state, outcome, statistics))
            while not outcome.exhausted():
                steps.append(apply_choice(expander, state, outcome, statistics))
                outcome.advance()
        else:
            steps.append(outcome)
    return steps
