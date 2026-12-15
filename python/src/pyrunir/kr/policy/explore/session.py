# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Explore how a policy program behaves on lifted tasks, centred on its Choose rules.

A `Session` holds a domain, a program and named tasks. Searches run lazily per task with
`StateMemorization.ALL`, so the full explored graph is available: which bindings a Choose
tried, which failed, and how large the failed subtrees were. Untried bindings can be
evaluated with a budgeted search that continues from the binding's target configuration.

Names (rules, tasks, feature expressions) are accepted only at the boundary (`Session.rule`,
`Session.task`, `Session.feature`); every other call takes and returns handles.

Feature values follow the program's semantics: Boolean and numerical expressions are evaluated
in the configuration after binding, like `:order`; a concept expression is evaluated at the
Choose source, where candidates are computed, and its value for a binding is membership.
"""

from __future__ import annotations

import difflib
import gc
import itertools
import os
import time
from collections.abc import Callable, Iterable, Mapping, Sequence
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from datetime import timedelta
from pathlib import Path
from typing import TypeVar

from pypddl.formalism import ParserOptions
from pytyr.formalism import Parser
from pytyr.planning import SearchBudget, lifted
from pytyr.planning.lifted.deterministic import gbfs_lazy
from pyyggdrasil.execution import ExecutionContext

from pyrunir.datasets import LiftedTaskSearchContext
from pyrunir.kr import DomainContext, LiftedTaskContext
from pyrunir.kr.dl import semantics
from pyrunir.kr.dl.semantics import (
    ConstructorBoolean,
    ConstructorConcept,
    ConstructorNumerical,
    EvaluationStorage,
    LiftedStateEvaluationContext,
)
from pyrunir.kr.policy import ProofStatus
from pyrunir.kr.policy import (
    ConceptChoice,
    LiftedProgramProofGraph,
    LiftedProgramProofResults,
    LiftedProgramSearchOptions,
    LiftedSuccessorExpander,
    Module,
    ModulePolicyGraph,
    ModuleState,
    Program,
    ProgramSearchStatistics,
    ProgramStateLifted,
    RoleChoice,
    RuleChooseConcept,
    RuleChooseRole,
    RuleVariant,
    StateMemorization,
    evaluate,
    find_lifted_solution,
    parse_program,
    structural_termination,
)
from pyrunir.kr.features import (
    FeatureBoolean,
    FeatureConcept,
    FeatureNumerical,
)
from pyrunir.kr.features.dl import (
    parse_boolean,
    parse_concept,
    parse_numerical,
)
from pyrunir.kr.policy.explore.graph import (
    atom_text,
    deltas,
    distinguishing_atoms,
    failure_category,
    is_choose,
    object_atoms,
    object_name,
    object_types,
    reachable_count,
    register_value,
    rewrite_choose_as_load,
    shortest_path,
    vertex_status,
)
from pyrunir.kr.policy.explore.results import (
    Alternative,
    BindingRef,
    Budget,
    BudgetExhaustedError,
    Category,
    ChoicePoint,
    ChooseRule,
    ChooseSummary,
    Contrast,
    DeadEnd,
    Failure,
    Feature,
    LoadTrial,
    ModuleTermination,
    Outcome,
    Plan,
    Separation,
    SessionOptions,
    Step,
    Task,
    TaskRun,
    TaskValidation,
    Termination,
    Validation,
    Value,
    Vertex,
    VertexRef,
)

_Item = TypeVar("_Item")
_Result = TypeVar("_Result")


def _action_of(successor: lifted.deterministic.SuccessorBuilderView) -> lifted.ActionTransitionBuilderView:
    """The action transition `successor` is by: a classical search's steps are actions, any other is an error."""
    transition = successor.label().variant()
    if not isinstance(transition, lifted.ActionTransitionBuilderView):
        msg = f"an explored step is an action, not {type(transition).__name__}"
        raise TypeError(msg)
    return transition


def resident_mib() -> float:
    """Resident memory of this process (Linux); 0 where /proc is unavailable."""
    try:
        statm = Path("/proc/self/statm").read_text(encoding="ascii")
    except OSError:
        return 0.0
    return int(statm.split()[1]) * os.sysconf("SC_PAGE_SIZE") / 2**20


_Expression = ConstructorConcept | ConstructorBoolean | ConstructorNumerical
_DeclaredFeature = FeatureConcept | FeatureBoolean | FeatureNumerical


@dataclass(slots=True)
class _Search:
    """One search and the solved/failed/unknown status of its vertices."""

    result: LiftedProgramProofResults
    seconds: float
    status: dict[int, bool | None] = field(default_factory=dict[int, bool | None])

    @property
    def graph(self) -> LiftedProgramProofGraph:
        """The explored search graph."""
        return self.result.graph


_DEFAULT_OPTIONS = SessionOptions()

_NUMERICAL_COMPARISONS = frozenset({"n_eq", "n_neq", "n_lt", "n_le", "n_gt", "n_ge"})
"""Boolean constructors over numericals, despite their `n_` prefix."""


def _abstract_cycle(module: Module, graph: ModulePolicyGraph) -> list[str]:
    """One cycle of `graph` as alternating states and rules.

    States are written `memory[true Booleans; positive numericals]`, rules as `--rule-->`.
    """
    booleans = [feature.variant().symbol() for feature in module.boolean_features()]
    numericals = [feature.variant().symbol() for feature in module.numerical_features()]

    def state(vertex: int) -> str:
        label = graph.vertex_value(vertex)
        true = [name for i, name in enumerate(booleans) if label.boolean_values & (1 << i)]
        positive = [name for i, name in enumerate(numericals) if label.numerical_values & (1 << i)]
        return f"{label.memory_state.name()}[{' '.join(true)}; {' '.join(positive)}]"

    cycle: list[str] = []
    edges = graph.find_cycle()
    for edge in edges:
        cycle += [state(edge.source), f"--{graph.edge_value(edge.id).symbol()}-->"]
    if edges:
        cycle.append(state(edges[-1].target))
    return cycle


def _choose_rules(module: Module) -> dict[str, ChooseRule]:
    """The Choose rules of `module` by name."""
    rules: dict[str, ChooseRule] = {}
    for bodies in module.memory_transitions():
        for body in bodies:
            variant = body.variant()
            if isinstance(variant, RuleChooseConcept | RuleChooseRole):
                rules[body.symbol()] = ChooseRule(body.symbol(), str(variant.slot().name()))
    return rules


class Session:
    """Lazy searches of one program on named tasks of one domain.

    `options.budget` limits every search the session starts; `options.total_seconds` limits their sum.
    """

    def __init__(
        self,
        domain: Path,
        program: str,
        tasks: Mapping[str, Path] | Sequence[Path],
        /,
        *,
        options: SessionOptions = _DEFAULT_OPTIONS,
    ) -> None:
        """Parse the domain and `program`, and name the tasks (by file stem when given as a sequence of paths)."""
        self._parser = Parser(Path(domain), ParserOptions())
        self._domain = DomainContext(self._parser.domain())
        self._task_paths = (
            dict(tasks) if isinstance(tasks, Mapping) else {Path(path).stem: Path(path) for path in tasks}
        )
        self._task_contexts: dict[str, LiftedTaskContext] = {}
        self._budget = options.budget
        self._total_seconds = options.total_seconds
        self._spent = 0.0
        self._batches = 0  # while parallel searches run, the batch's wall time is charged instead
        self._workers = options.workers
        self._release_mib = options.release_mib  # scans over many tasks evict their searches above this resident size
        self._binding_cache: dict[
            tuple[int, VertexRef], tuple[RuleVariant, list[tuple[str | None, ProgramStateLifted]]]
        ] = {}
        self._parse_cache: dict[tuple[int, Feature], _DeclaredFeature | _Expression] = {}
        self._initial = parse_program(program, self._parser.domain(), self._domain.policy_repository)
        self._initial_text = program
        self._initial_depths: dict[str, int | None] = {}
        self._searches: dict[str, _Search] = {}
        self._proofs: dict[str, _Search] = {}
        self._text = program
        self._program = parse_program(program, self._parser.domain(), self._domain.policy_repository)
        self._module = self._program.entry_mod()
        self._rules = _choose_rules(self._module)

    # -- boundary -----------------------------------------------------------------------------------------------------

    @property
    def tasks(self) -> tuple[Task, ...]:
        """All tasks of the session."""
        return tuple(Task(name) for name in self._task_paths)

    @property
    def spent_seconds(self) -> float:
        """Search time charged to the session's budget so far."""
        return self._spent

    def set_program(self, text: str, /) -> None:
        """Explore `text` from now on; earlier searches are discarded.

        A text that does not parse leaves the current program unchanged.

        Raises:
            ValueError: If `text` does not parse.
        """
        try:
            program = parse_program(text, self._parser.domain(), self._domain.policy_repository)
        except Exception as error:
            msg = f"the program was not changed: {error}"
            raise ValueError(msg) from error
        self._text = text
        self._program = program
        self._module = program.entry_mod()
        self.release()
        self._rules = _choose_rules(self._module)

    def release(self) -> None:
        """Drop every cached search, task context and binding.

        Later calls recompute them, as searches are deterministic. Task contexts keep every state a search
        interned, so this is what frees memory.
        """
        self._searches.clear()
        self._proofs.clear()
        self._binding_cache.clear()
        self._task_contexts.clear()
        gc.collect()

    @property
    def program(self) -> str:
        """The text of the explored program."""
        return self._text

    def task(self, name: str, /) -> Task:
        """The task named `name`.

        Raises:
            KeyError: If the session has no such task; the message names the closest task names.
        """
        if name not in self._task_paths:
            close = difflib.get_close_matches(name, self._task_paths, n=3)
            msg = f"unknown task {name!r}; {len(self._task_paths)} tasks" + (
                f", closest: {', '.join(close)}" if close else ""
            )
            raise KeyError(msg)
        return Task(name)

    def rule(self, name: str, /) -> ChooseRule:
        """The Choose rule of the entry module named `name`.

        Raises:
            KeyError: If the entry module has no such Choose rule.
        """
        if name not in self._rules:
            msg = f"no Choose rule {name!r}; Choose rules: {', '.join(sorted(self._rules)) or '(none)'}"
            raise KeyError(msg)
        return self._rules[name]

    def choose_rules(self) -> tuple[ChooseRule, ...]:
        """The Choose rules of the entry module."""
        return tuple(self._rules.values())

    def feature(self, expression: str, /) -> Feature:
        """A declared feature name or a concept, Boolean or numerical expression in the scope of the entry module."""
        declared = self._declared_features()
        if expression in declared:
            return declared[expression]
        self._parse(Feature(expression, self._expression_category(expression)))
        return Feature(expression, self._expression_category(expression))

    def vertex_ref(self, text: str, /) -> VertexRef:
        """`<task>:v<n>` for the execution search, `<task>:pv<n>` for the universal proof search."""
        task, _, vertex = text.rpartition(":")
        proof = vertex.startswith("pv")
        return VertexRef(self.task(task), int(vertex.removeprefix("pv" if proof else "v")), proof)

    # -- searches -----------------------------------------------------------------------------------------------------

    def run(self, task: Task, /, *, prove: bool = False) -> TaskRun:
        """The execution (or with `prove`, the universal proof) of the program on `task`."""
        search = self._search(task, prove=prove)
        result = search.result
        graph = result.graph
        initial = next((v for v in graph.vertices() if graph.vertex_value(v).is_initial), None)
        failure = (
            None
            if result.status == ProofStatus.SUCCESS
            else next(iter((*result.open_states, *result.deadend_states)), None)
        )
        goals = {v for v in graph.vertices() if graph.vertex_value(v).is_goal}
        target: set[int] = (
            goals if result.status == ProofStatus.SUCCESS else ({failure} if failure is not None else set())
        )
        path = shortest_path(graph, initial, target) if initial is not None and target else []
        statistics: ProgramSearchStatistics = result.statistics
        return TaskRun(
            task=task,
            status=result.status.name.lower(),
            category=failure_category(result),
            num_expanded=statistics.num_expanded,
            num_generated=statistics.num_generated,
            num_backtracks=statistics.num_backtracks,
            choice_depth=statistics.choice_depth,
            choice_width=statistics.choice_width,
            seconds=search.seconds,
            failure=VertexRef(task, failure, prove) if failure is not None else None,
            path=tuple(VertexRef(task, v, prove) for v in path),
        )

    def validate(self, tasks: Iterable[Task] | None = None, /) -> Validation:
        """Execute and prove the program on `tasks` (default: all), like the learning loop's validation."""
        tasks = list(tasks) if tasks is not None else list(self.tasks)

        def outcome(result: LiftedProgramProofResults) -> str:
            if result.status == ProofStatus.SUCCESS:
                return "passed"
            if result.status == ProofStatus.FAILURE:
                return f"failed ({failure_category(result)})"
            return f"unavailable ({result.status.name.lower()})"

        proofs = dict(
            zip(
                tasks,
                self._scan(tasks, lambda task: outcome(self._search(task, prove=True).result), prove=True),
                strict=True,
            )
        )

        def row(task: Task) -> TaskValidation:
            search = self._search(task)
            execute = search.result
            return TaskValidation(
                task,
                outcome(execute),
                proofs[task],
                execute.statistics.choice_depth if execute.status == ProofStatus.SUCCESS else None,
                1000 * search.seconds / max(execute.statistics.num_expanded, 1),
            )

        rows = self._scan(tasks, row)
        if self._text == self._initial_text:
            return Validation(tuple(rows))
        return Validation(tuple(rows), self._initial_choice_depths(tasks))

    def _initial_choice_depths(self, tasks: Sequence[Task]) -> dict[Task, int]:
        """Choice depth of the session's initial program on the tasks it executes successfully."""

        def depth(task: Task) -> int | None:
            if task.name not in self._initial_depths:
                result, _ = self._find(task, self._budget, program=self._initial)
                self._initial_depths[task.name] = (
                    result.statistics.choice_depth if result.status == ProofStatus.SUCCESS else None
                )
            return self._initial_depths[task.name]

        depths = self._parallel(depth, tasks)
        return {task: value for task, value in zip(tasks, depths, strict=True) if value is not None}

    def termination(self) -> Termination:
        """Structural termination of the program.

        For each module that does not terminate, the rules left on cycles and one cycle of its abstract policy graph.
        """
        result = structural_termination(self._program)
        modules: list[ModuleTermination] = []
        for module, module_result in zip(self._program.modules(), result.module_results, strict=True):
            if module_result.is_terminating():
                continue
            sieve = module_result.sieve_result
            surviving = tuple(rule.symbol() for rule in sieve.surviving_rules) if sieve is not None else ()
            cycle = _abstract_cycle(module, sieve.counterexample) if sieve is not None else []
            modules.append(
                ModuleTermination(
                    str(module.symbol().name()), module_result.status.name.lower(), surviving, tuple(cycle)
                )
            )
        return Termination(
            result.is_terminating(),
            result.status.name.lower(),
            tuple(modules),
            tuple(rule.symbol() for rule in result.recursive_call_rules),
        )

    def failures(
        self, tasks: Iterable[Task] | None = None, /, *, prove: bool = False, locate: Budget | None = None
    ) -> list[Failure]:
        """Every task whose execution (or with `prove`, universal proof) does not succeed.

        Each failure has its failure vertex, memory state, registers, and how many applicable actions no rule admits
        there; with a `locate` budget also the step that makes the task unsolvable (`dead_end`).
        """
        failures: list[Failure] = []
        for run in self.runs(tasks, prove=prove):
            if run.status == "success":
                continue
            if run.failure is None:
                failures.append(Failure(run, None, {}, None, None))
                continue
            vertex = self.vertex(run.failure)
            steps = self.successors(run.failure)
            located = self.dead_end(run.task, locate, prove=prove) if locate is not None else None
            failures.append(
                Failure(
                    run, vertex.memory, vertex.registers, sum(step.rule is None for step in steps), len(steps), located
                )
            )
        return failures

    def runs(self, tasks: Iterable[Task] | None = None, /, *, prove: bool = False) -> list[TaskRun]:
        """The execution (or with `prove`, the universal proof) of the program on each of `tasks` (default: all)."""
        tasks = list(tasks) if tasks is not None else list(self.tasks)
        return self._scan(tasks, lambda task: self.run(task, prove=prove), prove=prove)

    # -- choice points -------------------------------------------------------------------------------------------------

    def chooses(self, tasks: Iterable[Task] | None = None, /) -> list[ChooseSummary]:
        """One row per Choose rule over the choice points on each task's path (goal or failure)."""
        tasks = list(tasks) if tasks is not None else list(self.tasks)
        rows: dict[str, list[ChoicePoint]] = {name: [] for name in self._rules}
        for points in self._scan(tasks, self._points_on_path):
            for point in points:
                rows[point.rule.name].append(point)
        return [
            ChooseSummary(
                rule=self._rules[name],
                occurrences=sum(point.width > 1 for point in points),
                tasks=len({point.vertex.task for point in points}),
                max_width=max((point.width for point in points), default=0),
                failed_bindings=sum(point.failed for point in points),
                points_with_failure=sum(point.failed > 0 for point in points),
                untried_bindings=sum(point.untried for point in points),
            )
            for name, points in rows.items()
        ]

    def points(self, rule: ChooseRule, /, tasks: Iterable[Task] | None = None, limit: int = 20) -> list[ChoicePoint]:
        """Choice points of `rule` on paths, most informative first: with failures, then with more bindings."""
        tasks = list(tasks) if tasks is not None else list(self.tasks)
        points = [
            point
            for points in self._scan(tasks, self._points_on_path)
            for point in points
            if point.rule == rule and point.width > 1
        ]
        points.sort(key=lambda point: (-point.failed, -point.width, point.vertex.task.name, point.vertex.vertex))
        return points[:limit]

    def alternatives(self, point: ChoicePoint | VertexRef, /, budget: Budget | None = None) -> list[Alternative]:
        """Every binding of the Choose at the point, in `:order` rank, with its outcome.

        Tried bindings come from the session's search. Untried ones are searched from their target
        configuration only when `budget` is given; otherwise their outcome is `untried`.
        """
        ref = point.vertex if isinstance(point, ChoicePoint) else point
        search = self._search(ref.task, prove=ref.proof)
        graph = search.graph
        rule, bindings = self._bindings(ref)
        tried = {
            register_value(graph.vertex_value(graph.target(edge)).program_state.module_state(), rule): edge
            for edge in graph.out_edges(ref.vertex)
            if is_choose(graph.edge_value(edge).rule)
        }
        rows: list[tuple[str, int, Outcome, str | None, int | None, ProgramStateLifted]] = []
        for rank, (binding, target) in enumerate(bindings, 1):
            name = str(binding)
            if binding in tried:
                child = graph.target(tried[binding])
                solved = search.status.get(child)
                outcome: Outcome = "succeeded" if solved is True else "failed" if solved is False else "unknown"
                ending = self._ending(search, child) if outcome == "failed" else None
                rows.append((name, rank, outcome, ending, reachable_count(graph, child), target))
            elif budget is not None:
                result, _ = self._find(ref.task, budget, start=target)
                outcome = (
                    "succeeds"
                    if result.status == ProofStatus.SUCCESS
                    else "fails"
                    if result.status == ProofStatus.FAILURE
                    else "unknown"
                )
                rows.append(
                    (
                        name,
                        rank,
                        outcome,
                        failure_category(result) if outcome == "fails" else None,
                        result.statistics.num_expanded,
                        target,
                    )
                )
            else:
                rows.append((name, rank, "untried", None, None, target))
        task_context = self._task_context(ref.task)
        source = graph.vertex_value(ref.vertex).program_state
        values = [self._feature_values(task_context, source, row[5], rule, row[0]) for row in rows]
        reference = next((i for i, row in enumerate(rows) if row[2] in ("succeeded", "succeeds")), 0)
        atoms = distinguishing_atoms(
            [object_atoms(source.state().unpack(), row[0]) for row in rows],
            object_types(source.state().unpack()),
            [row[0] for row in rows],
        )
        return [
            Alternative(
                binding=BindingRef(ref, name),
                rank=rank,
                outcome=outcome,
                ending=ending,
                states=states,
                deltas={
                    key: (values[reference][key], value)
                    for key, value in values[i].items()
                    if values[reference][key] != value
                },
                atoms=atoms[i][:12],
            )
            for i, (name, rank, outcome, ending, states, _) in enumerate(rows)
        ]

    def contrast(
        self,
        rule: ChooseRule,
        /,
        tasks: Iterable[Task] | None = None,
        budget: Budget | None = None,
        max_points: int = 50,
    ) -> Contrast:
        """Successful against failed bindings of `rule` at the same points.

        The declared features are ranked by how they order the pairs.
        """
        pairs: list[tuple[BindingRef, BindingRef]] = []
        decided = undecided = 0
        for point in self.points(rule, tasks, limit=max_points):
            alternatives = self.alternatives(point, budget)
            good = [a.binding for a in alternatives if a.outcome in ("succeeded", "succeeds")]
            bad = [a.binding for a in alternatives if a.outcome in ("failed", "fails")]
            if good and bad:
                decided += 1
                pairs.extend((g, b) for g in good for b in bad)
            else:
                undecided += 1
        ranking = sorted(
            (self.separation(feature, pairs) for feature in self._declared_features().values()),
            key=lambda separation: (-separation.score, -separation.pairs, str(separation.feature)),
        )
        return Contrast(rule, tuple(pairs), decided, undecided, tuple(ranking))

    def separation(self, feature: Feature, pairs: Contrast | Sequence[tuple[BindingRef, BindingRef]], /) -> Separation:
        """How `feature` compares the successful with the failed binding of each pair."""
        pairs = pairs.pairs if isinstance(pairs, Contrast) else pairs
        higher = lower = equal = 0
        for good, bad in pairs:
            a, b = self.value(feature, good), self.value(feature, bad)
            if a == b:
                equal += 1
            elif a > b:
                higher += 1
            else:
                lower += 1
        return Separation(feature, len(pairs), higher, lower, equal)

    def value(self, feature: Feature, binding: BindingRef, /) -> Value:
        """`feature` for one binding: membership at the Choose source for concepts, else the value after binding."""
        ref = binding.point
        _, bindings = self._bindings(ref)
        target = next(state for name, state in bindings if str(name) == binding.binding)
        source = self._search(ref.task, prove=ref.proof).graph.vertex_value(ref.vertex).program_state
        task_context = self._task_context(ref.task)
        return self._evaluate(
            task_context, feature, source if feature.category == "concept" else target, binding.binding
        )

    # -- ablation ------------------------------------------------------------------------------------------------------

    def try_load(self, rule: ChooseRule, /, tasks: Iterable[Task] | None = None) -> LoadTrial:
        """Execute and prove the program with `rule`'s Choose bodies replaced by Loads.

        A Load takes the first binding and never backtracks.
        """
        tasks = list(tasks) if tasks is not None else list(self.tasks)
        text = rewrite_choose_as_load(str(self._program), rule.name)
        program = parse_program(text, self._parser.domain(), self._domain.policy_repository)
        if not structural_termination(program).is_terminating():
            return LoadTrial(rule, terminating=False, passed=(), failed=(), unavailable=(), choice_depth=(0, 0))
        self._prefetch(tasks)
        before = {task: self._search(task).result for task in tasks}

        def trial(task: Task) -> tuple[Task, LiftedProgramProofResults, LiftedProgramProofResults]:
            execute, _ = self._find(task, self._budget, program=program)
            prove, _ = self._find(task, self._budget, program=program, universal=True)
            return task, execute, prove

        passed: list[Task] = []
        failed: list[tuple[Task, str, str]] = []
        unavailable: list[tuple[Task, str]] = []
        depth_before = depth_after = 0
        for task, execute, prove in self._parallel(trial, tasks):
            stages = (("execute", execute), ("prove", prove))
            bad = [(stage, r) for stage, r in stages if r.status == ProofStatus.FAILURE]
            open_ = [(stage, r) for stage, r in stages if r.status not in (ProofStatus.SUCCESS, ProofStatus.FAILURE)]
            if bad:
                failed.append((task, bad[0][0], failure_category(bad[0][1]) or "failure"))
            elif open_:
                unavailable.append((task, open_[0][0]))
            else:
                passed.append(task)
                depth_before += before[task].statistics.choice_depth
                depth_after += execute.statistics.choice_depth
        return LoadTrial(
            rule,
            terminating=True,
            passed=tuple(passed),
            failed=tuple(failed),
            unavailable=tuple(unavailable),
            choice_depth=(depth_before, depth_after),
        )

    # -- vertices ------------------------------------------------------------------------------------------------------

    def vertex(self, ref: VertexRef, /) -> Vertex:
        """Memory state, registers, declared Boolean and numerical feature values and fluent atoms at `ref`."""
        label = self._search(ref.task, prove=ref.proof).graph.vertex_value(ref.vertex)
        program_state = label.program_state
        module_state = program_state.module_state()
        module = module_state.mod()
        registers: dict[str, str | None] = {
            **{
                str(r.name()): object_name(v)
                for r, v in zip(module.concept_registers(), module_state.registers().concept_values(), strict=True)
            },
            **{
                str(r.name()): object_name(v)
                for r, v in zip(module.role_registers(), module_state.registers().role_values(), strict=True)
            },
        }
        task_context = self._task_context(ref.task)
        features = self._feature_values(task_context, program_state, program_state, None, None)
        return Vertex(
            ref=ref,
            memory=str(module_state.memory_state().name()),
            registers=registers,
            atoms=tuple(atom_text(atom) for atom in program_state.state().unpack().fluent_atoms()),
            features=features,
            goal=label.is_goal,
        )

    def successors(self, ref: VertexRef, /) -> list[Step]:
        """Every applicable action in the vertex's state, the rule that admits it there, and its feature deltas.

        The rule is None when no rule admits the action. At a failure vertex this shows which moves the conditions
        and effects forbid.
        """
        task_context = self._task_context(ref.task)
        search = task_context.search_context
        program_state = self._search(ref.task, prove=ref.proof).graph.vertex_value(ref.vertex).program_state
        module_state = program_state.module_state()
        expander = LiftedSuccessorExpander(task_context, self._program)
        before = self._state_values(task_context, program_state.state().unpack(), module_state)
        node = lifted.NodeBuilder(state=program_state.state().index(), metric=0.0, total_cost=0.0, total_time=0.0).view(
            search.state_repository
        )
        environment = lifted.deterministic.Environment(
            search.successor_generator, search.state_repository, search.axiom_evaluator
        )
        steps: list[Step] = []
        for successor in environment.successors(node):
            rule = expander.matching_rule(program_state, successor)
            after = self._state_values(task_context, successor.node().state().unpack(), module_state)
            steps.append(
                Step(
                    str(_action_of(successor).binding()),
                    None if rule is None else rule.symbol(),
                    deltas(before, after),
                )
            )
        return steps

    def plan(self, ref: VertexRef, /, budget: Budget | None = None) -> Plan:
        """A plan from the vertex's state to the goal by lazy GBFS with FF; it need not follow the program.

        Each step shows its feature deltas under the vertex's registers and arguments.
        """
        budget = budget or self._budget
        task_context = self._task_context(ref.task)
        search = task_context.search_context
        module_state = (
            self._search(ref.task, prove=ref.proof).graph.vertex_value(ref.vertex).program_state.module_state()
        )
        state = self._search(ref.task, prove=ref.proof).graph.vertex_value(ref.vertex).program_state.state().unpack()
        options = gbfs_lazy.Options()
        options.start_node = lifted.NodeBuilder(
            state=state.pack().index(), metric=0.0, total_cost=0.0, total_time=0.0
        ).view(search.state_repository)
        options.search_budget = SearchBudget(
            max_num_states=budget.max_states, max_time=timedelta(seconds=budget.max_seconds)
        )
        self._check_budget()
        started = time.monotonic()
        found = gbfs_lazy.find_solution(
            lifted.deterministic.Environment(
                search.successor_generator, search.state_repository, search.axiom_evaluator
            ),
            lifted.FFRPGHeuristic(search.task, search.execution_context),
            options,
        )
        self._spent += time.monotonic() - started
        steps: list[Step] = []
        if found.plan is not None:
            source = found.plan.start_node().state().unpack()
            before = self._state_values(task_context, source, module_state)
            for successor in found.plan.successors():
                after = self._state_values(task_context, successor.node().state().unpack(), module_state)
                steps.append(Step(str(_action_of(successor).binding()), "", deltas(before, after)))
                before = after
        return Plan(ref, found.status.name.lower(), tuple(steps))

    def dead_end(self, task: Task, /, budget: Budget | None = None, *, prove: bool = False) -> DeadEnd:
        """Where the failure path of `task` makes the task unsolvable.

        Dead ends are absorbing, so a binary search with plan searches finds the step from the last solvable to the
        first unsolvable state.

        Raises:
            ValueError: If the run of `task` has no path.
        """
        path = self.run(task, prove=prove).path
        if not path:
            msg = f"{task.name} has no failure path"
            raise ValueError(msg)
        unknown = False

        def solvable(ref: VertexRef) -> bool:
            nonlocal unknown
            status = self.plan(ref, budget).status
            if status not in ("solved", "exhausted", "unsolvable"):
                unknown = True
            return status not in ("exhausted", "unsolvable")

        if solvable(path[-1]):
            return DeadEnd(task, path[-1], None, None, None, unknown)
        if not solvable(path[0]):
            return DeadEnd(task, None, path[0], None, None, unknown)
        low, high = 0, len(path) - 1  # path[low] solvable, path[high] dead
        while high - low > 1:
            middle = (low + high) // 2
            if solvable(path[middle]):
                low = middle
            else:
                high = middle
        graph = self._search(task, prove=prove).graph
        edge = next(edge for edge in graph.out_edges(path[low].vertex) if graph.target(edge) == path[high].vertex)
        label = graph.edge_value(edge)
        return DeadEnd(
            task,
            path[low],
            path[high],
            None if label.rule is None else label.rule.symbol(),
            None if label.action is None else str(label.action),
            unknown,
        )

    # -- internals -----------------------------------------------------------------------------------------------------

    def _state_values(
        self, task_context: LiftedTaskContext, state: lifted.StateBuilderView, module_state: ModuleState
    ) -> dict[str, Value]:
        storage = EvaluationStorage(task_context.dl_denotation_repository)
        context = LiftedStateEvaluationContext(
            state, task_context.dl_builder, storage, module_state.arguments(), module_state.registers()
        )
        values: dict[str, Value] = {}
        for feature in self._module.boolean_features():
            values[feature.variant().symbol()] = evaluate(feature, context).value()
        for feature in self._module.numerical_features():
            values[feature.variant().symbol()] = evaluate(feature, context).value()
        return values

    def _task_context(self, task: Task) -> LiftedTaskContext:
        if task.name not in self._task_contexts:
            planning_task = self._parser.parse_task(self._task_paths[task.name], ParserOptions())
            self._task_contexts[task.name] = LiftedTaskContext(
                self._domain, LiftedTaskSearchContext(lifted.Task(planning_task), ExecutionContext(1))
            )
        return self._task_contexts[task.name]

    def _find(
        self,
        task: Task,
        budget: Budget,
        *,
        program: Program | None = None,
        universal: bool = False,
        start: ProgramStateLifted | None = None,
    ) -> tuple[LiftedProgramProofResults, float]:
        self._check_budget()
        program = program or self._program
        if not structural_termination(program).is_terminating():
            msg = "the program is not structurally terminating; `termination` shows the rules that keep a cycle"
            raise ValueError(msg)
        options = LiftedProgramSearchOptions()
        options.universal = universal
        options.state_memorization = StateMemorization.ALL
        options.max_num_states = budget.max_states
        options.max_time = timedelta(seconds=budget.max_seconds)
        options.start_state = start
        started = time.monotonic()
        result = find_lifted_solution(self._task_context(task), program, options)
        seconds = time.monotonic() - started
        if self._batches == 0:
            self._spent += seconds
        return result, seconds

    def _check_budget(self) -> None:
        """Raise `BudgetExhaustedError` if the session's search budget is used up."""
        if self._spent >= self._total_seconds:
            msg = f"the session's search budget of {self._total_seconds:.0f} s is used up"
            raise BudgetExhaustedError(msg)

    def _parallel(self, function: Callable[[_Item], _Result], items: Sequence[_Item]) -> list[_Result]:
        """`function` over `items` on the session's workers; the budget is charged the batch's wall time."""
        started = time.monotonic()
        self._batches += 1
        try:
            with ThreadPoolExecutor(self._workers) as pool:
                return list(pool.map(function, items))
        finally:
            self._batches -= 1
            self._spent += time.monotonic() - started

    def _search(self, task: Task, *, prove: bool = False) -> _Search:
        searches = self._proofs if prove else self._searches
        if task.name not in searches:
            result, seconds = self._find(task, self._budget, universal=prove)
            searches[task.name] = _Search(result, seconds, vertex_status(result))
        return searches[task.name]

    def _scan(
        self, tasks: Sequence[Task], per_task: Callable[[Task], _Result], /, *, prove: bool = False
    ) -> list[_Result]:
        """`per_task` over `tasks` in batches of the session's workers.

        Above `release_mib` each batch's searches are evicted once it is done, so a scan over many tasks never holds
        all their graphs. Evicted searches are recomputed on demand (searches are deterministic).
        """
        results: list[_Result] = []
        for start in range(0, len(tasks), self._workers):
            batch = tasks[start : start + self._workers]
            self._prefetch(batch, prove=prove)
            results.extend(per_task(task) for task in batch)
            if self._release_mib is not None and resident_mib() > self._release_mib:
                self._evict(batch)
        return results

    def _evict(self, tasks: Sequence[Task], /) -> None:
        names = {task.name for task in tasks}
        for name in names:
            self._searches.pop(name, None)
            self._proofs.pop(name, None)
            self._task_contexts.pop(name, None)
        for key in [key for key in self._binding_cache if key[1].task.name in names]:
            del self._binding_cache[key]
        gc.collect()

    def _prefetch(self, tasks: Sequence[Task], *, prove: bool = False) -> None:
        searches = self._proofs if prove else self._searches
        missing = [task for task in tasks if task.name not in searches]
        for task in missing:
            self._task_context(task)

        def find(task: Task) -> tuple[LiftedProgramProofResults, float]:
            return self._find(task, self._budget, universal=prove)

        for task, (result, seconds) in zip(missing, self._parallel(find, missing), strict=True):
            searches[task.name] = _Search(result, seconds, vertex_status(result))

    def _points_on_path(self, task: Task) -> list[ChoicePoint]:
        search = self._search(task)
        graph = search.graph
        run = self.run(task)
        on_path = [ref.vertex for ref in run.path]
        next_on_path = dict(itertools.pairwise(on_path))
        points: list[ChoicePoint] = []
        for vertex in on_path:
            edges = [edge for edge in graph.out_edges(vertex) if is_choose(graph.edge_value(edge).rule)]
            if not edges:
                continue
            ref = VertexRef(task, vertex)
            rule, bindings = self._bindings(ref)
            children = [graph.target(edge) for edge in edges]
            successor = next_on_path.get(vertex)
            chosen = next((rank for rank, edge in enumerate(edges, 1) if graph.target(edge) == successor), None)
            solved = search.status.get(successor) if successor is not None else None
            points.append(
                ChoicePoint(
                    vertex=ref,
                    rule=self._rules[rule.symbol()],
                    width=len(bindings),
                    chosen=chosen if solved is True else None,
                    failed=sum(search.status.get(child) is False for child in children),
                    untried=len(bindings) - len(edges),
                )
            )
        return points

    def _bindings(self, ref: VertexRef) -> tuple[RuleVariant, list[tuple[str | None, ProgramStateLifted]]]:
        """The Choose rule at `ref` and its bindings in `:order` rank as (object name, target program state)."""
        key = (id(self._program), ref)
        if key in self._binding_cache:
            return self._binding_cache[key]
        task_context = self._task_context(ref.task)
        graph = self._search(ref.task, prove=ref.proof).graph
        source = graph.vertex_value(ref.vertex).program_state
        expander = LiftedSuccessorExpander(task_context, self._program)
        choices: list[ConceptChoice | RoleChoice] = []

        def emit(expansion: object) -> bool:
            if isinstance(expansion, (ConceptChoice, RoleChoice)):
                choices.append(expansion)
            return True

        # The generated stub types `emit` as a bare Callable, whose parameters pyright cannot know.
        expander.for_each_successor(source, ProgramSearchStatistics(), emit, lambda: False)
        choice = choices[0]
        rule = choice.rule
        bindings: list[tuple[str | None, ProgramStateLifted]] = []
        while not choice.exhausted():
            step = expander.apply_choice(source, choice, ProgramSearchStatistics())
            bindings.append((register_value(step.target.module_state(), rule), step.target))
            choice.advance()
        self._binding_cache[key] = (rule, bindings)
        return rule, bindings

    def _ending(self, search: _Search, vertex: int) -> str:
        result = search.result
        if vertex in set(result.open_states):
            return "open_state"
        if vertex in set(result.deadend_states):
            return "empty_choose"
        return "subtree"

    def _declared_features(self) -> dict[str, Feature]:
        features: dict[str, Feature] = {}
        for feature in self._module.concept_features():
            features[feature.variant().symbol()] = Feature(
                feature.variant().symbol(), "concept", feature.variant().symbol()
            )
        for feature in self._module.boolean_features():
            features[feature.variant().symbol()] = Feature(
                feature.variant().symbol(), "boolean", feature.variant().symbol()
            )
        for feature in self._module.numerical_features():
            features[feature.variant().symbol()] = Feature(
                feature.variant().symbol(), "numerical", feature.variant().symbol()
            )
        return features

    def _expression_category(self, expression: str) -> Category:
        head = expression.strip().lstrip("(").split(None, 1)[0]
        prefix = head.split("_", 1)[0]
        if head in _NUMERICAL_COMPARISONS:
            return "boolean"
        if prefix == "c":
            return "concept"
        if prefix == "b":
            return "boolean"
        if prefix == "n":
            return "numerical"
        msg = (
            f"{expression!r} is neither a declared feature nor a concept (c_), Boolean (b_) or numerical (n_) "
            "expression"
        )
        raise ValueError(msg)

    def _parse(self, feature: Feature) -> _DeclaredFeature | _Expression:
        key = (id(self._program), feature)
        if key not in self._parse_cache:
            domain, repository = self._parser.domain(), self._domain.policy_repository
            parsed: _DeclaredFeature | _Expression
            if feature.name is not None:
                declared: Sequence[_DeclaredFeature] = (
                    self._module.concept_features()
                    if feature.category == "concept"
                    else self._module.boolean_features()
                    if feature.category == "boolean"
                    else self._module.numerical_features()
                )
                parsed = next(f for f in declared if f.variant().symbol() == feature.name)
            elif feature.category == "concept":
                parsed = parse_concept(feature.expression, domain, self._module, repository)
            elif feature.category == "boolean":
                parsed = parse_boolean(feature.expression, domain, self._module, repository)
            else:
                parsed = parse_numerical(feature.expression, domain, self._module, repository)
            self._parse_cache[key] = parsed
        return self._parse_cache[key]

    def _context(
        self, task_context: LiftedTaskContext, program_state: ProgramStateLifted
    ) -> LiftedStateEvaluationContext:
        storage = EvaluationStorage(task_context.dl_denotation_repository)
        module_state = program_state.module_state()
        return LiftedStateEvaluationContext(
            program_state.state().unpack(),
            task_context.dl_builder,
            storage,
            module_state.arguments(),
            module_state.registers(),
        )

    def _evaluate(
        self, task_context: LiftedTaskContext, feature: Feature, program_state: ProgramStateLifted, binding: str | None
    ) -> Value:
        parsed = self._parse(feature)
        context = self._context(task_context, program_state)
        if isinstance(parsed, (FeatureConcept, ConstructorConcept)):
            denotation = (
                evaluate(parsed, context)
                if isinstance(parsed, FeatureConcept)
                else semantics.evaluate(parsed, context)
            )
            members = {str(member.name()) for member in denotation.views()}
            return binding in members if binding is not None else len(members)
        if isinstance(parsed, FeatureBoolean):
            return evaluate(parsed, context).value()
        if isinstance(parsed, FeatureNumerical):
            return evaluate(parsed, context).value()
        return semantics.evaluate(parsed, context).value()

    def _feature_values(
        self,
        task_context: LiftedTaskContext,
        source: ProgramStateLifted,
        target: ProgramStateLifted,
        rule: RuleVariant | None,
        binding: str | None,
    ) -> dict[str, Value]:
        """Declared features for a binding (concepts: membership at the source) or, without a rule, at one state."""
        values: dict[str, Value] = {}
        for name, feature in self._declared_features().items():
            if feature.category == "concept":
                if rule is None:
                    continue
                values[name] = self._evaluate(task_context, feature, source, binding)
            else:
                values[name] = self._evaluate(task_context, feature, target, None)
        return values
