# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import gc
from collections import Counter
from pathlib import Path
from typing import TypedDict, cast

import pytest
from fixture_utils import FIXTURE_ROOT, load_fixture, read_fixture
from planning_utils import planning_module
from policy_execution_utils import ExecutionStep, Outcome, collect_steps
from pypddl.formalism import ParserOptions
from pypddl_datasets import data_root
from pytyr.formalism import LiftedPlanningTask, Parser, PlanningDomain, RowActionVariantLifted
from pytyr.planning.ground import Task as GroundTask
from pytyr.planning.ground.deterministic import OwnedPlanBuilderView as GroundPackedPlan
from pytyr.planning.lifted import GroundTaskInstantiationOptions, Task
from pyyggdrasil.execution import ExecutionContext
from pyyggdrasil.formalism import RowSchema

from pyrunir.datasets import GroundTaskSearchContext, LiftedTaskSearchContext, StateGraphEdgeLabelData
from pyrunir.kr import (
    ArityMismatchError,
    DomainContext,
    DuplicateDefinitionError,
    GroundTaskContext,
    InvalidExpressionError,
    LiftedTaskContext,
    ParseError,
    SemanticError,
    UndefinedSymbolError,
    policy,
)
from pyrunir.kr.classifier import parse_classifier
from pyrunir.kr.datalog.outputs import DatalogFeatureRelation
from pyrunir.kr.policy import ProofStatus


class ExecutionFixture(TypedDict):
    name: str
    program_file: str
    universal: bool


class ExecutionOutcomeFixture(ExecutionFixture):
    status: str
    num_vertices: int
    num_edges: int
    num_deadends: int
    has_open_states: bool


class ModuleFactoryFixture(TypedDict):
    name: str
    relation_features: int
    boolean_features: int
    numerical_features: int
    transitions: int
    syntactic_complexity: int


class ProgramFactoryFixture(TypedDict):
    entry: str
    modules: list[str]
    syntactic_complexity: int


_EXECUTION_SUITE = load_fixture("kr/policy/execution.json")
EXECUTION_CASES = cast("list[ExecutionFixture]", _EXECUTION_SUITE["cases"])
_MODULE_FACTORY_SUITE = load_fixture("kr/policy/description_logic/module_factory.json")
MODULE_FACTORY_CASES = cast("list[ModuleFactoryFixture]", _MODULE_FACTORY_SUITE["modules"])
PROGRAM_FACTORY_CASE = cast("ProgramFactoryFixture", _MODULE_FACTORY_SUITE["program"])
_FORMATTER_FRAGMENTS = load_fixture("kr/policy/formatter_fragments.json")
MODULE_FACTORY_CONTROL_FRAGMENT = cast("str", _FORMATTER_FRAGMENTS["module_factory_control"])


def _blocksworld_data_dir() -> Path:
    return data_root() / "classical" / "profiling" / "blocksworld-large-simple"


def _planning_task_and_domain() -> tuple[LiftedPlanningTask, PlanningDomain]:
    data_dir = _blocksworld_data_dir()
    parser = Parser(data_dir / "domain.pddl", ParserOptions())
    planning_task = parser.parse_task(data_dir / "p-100-2.pddl", ParserOptions())
    return planning_task, parser.domain()


def _ground_context_and_domain() -> tuple[GroundTaskContext, PlanningDomain, GroundTask]:
    planning_task, planning_domain = _planning_task_and_domain()
    execution_context = ExecutionContext(1)
    lifted_task = Task(planning_task)
    ground_task = lifted_task.instantiate_ground_task(execution_context, GroundTaskInstantiationOptions()).task
    search_context = GroundTaskSearchContext(ground_task, execution_context)
    return GroundTaskContext(DomainContext(planning_domain), search_context), planning_domain, ground_task


def _terminating_context_and_program() -> tuple[GroundTaskContext, PlanningDomain, policy.Program]:
    directory = FIXTURE_ROOT / "kr/policy/choose"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    task = Task(parser.parse_task(directory / "task.pddl", ParserOptions()))
    execution = ExecutionContext(1)
    ground_task = task.instantiate_ground_task(execution, GroundTaskInstantiationOptions()).task
    context = GroundTaskContext(
        DomainContext(parser.domain()),
        GroundTaskSearchContext(ground_task, execution),
    )
    program = policy.parse_program(
        """(:program (:entry main)
      (:module (:symbol main) (:arguments) (:registers)
        (:entry m0) (:memory m0 m1 m2)
        (:features
          (:relation (:symbol here) (:expression (q_atomic_state "at")))
          (:relation (:symbol good) (:expression (c_and (q_atomic_state "candidate") (c_not (q_atomic_state "bad")))))
          (:relation (:symbol goal) (:expression (q_atomic_goal "at" true))))
        (:rules
          (:rule (:symbol first) (:expression (:source-memory m0) (:target-memory m1)
            (:do (:conditions) (:action "move") (:arguments here good) (:effects))))
          (:rule (:symbol second) (:expression (:source-memory m1) (:target-memory m2)
            (:do (:conditions) (:action "move") (:arguments here goal) (:effects)))))))""",
        parser.domain(),
        context.domain_context.policy_repository,
    )
    return context, parser.domain(), program


def _repositories() -> tuple[PlanningDomain, policy.Repository]:
    planning_domain = Parser(_blocksworld_data_dir() / "domain.pddl", ParserOptions()).domain()
    repository = policy.Repository(planning_domain)
    return planning_domain, repository


def _assert_diagnostic_at(error: SemanticError, source: str, marker: str) -> None:
    offset = source.index(marker)
    line_start = source.rfind("\n", 0, offset) + 1
    line_end = source.find("\n", offset)
    if line_end < 0:
        line_end = len(source)
    message = str(error)
    assert f"In line {source.count(chr(10), 0, offset) + 1}:" in message
    assert source[line_start:line_end] in message
    location = error.diagnostic.location
    assert location is not None
    assert location.source.text == source
    assert location.begin == len(source[:offset].encode("utf-8"))
    assert location.line == source.count(chr(10), 0, offset) + 1


def test_paper_module_factory_descriptions_parse_and_format_round_trip() -> None:
    planning_domain, repository = _repositories()
    descriptions = policy.ModuleFactory.create_bonet_et_al_icaps2024_descriptions()

    modules = policy.parse_modules(descriptions, planning_domain, repository)

    assert [module.symbol().name() for module in modules] == [case["name"] for case in MODULE_FACTORY_CASES]
    assert len(modules) == len(MODULE_FACTORY_CASES)
    for module, case in zip(modules, MODULE_FACTORY_CASES, strict=True):
        assert len(module.relation_features()) == case["relation_features"]
        assert len(module.boolean_features()) == case["boolean_features"]
        assert len(module.numerical_features()) == case["numerical_features"]
        assert len(module.memory_transitions()) == case["transitions"]
        assert module.syntactic_complexity() == case["syntactic_complexity"]
    assert "(:symbol blocks)" in str(modules[3])
    for feature in (
        next(feature for module in modules for feature in module.relation_features()),
        next(feature for module in modules for feature in module.boolean_features()),
        next(feature for module in modules for feature in module.numerical_features()),
    ):
        variant = feature.variant()
        assert not isinstance(variant, DatalogFeatureRelation)
        assert feature.syntactic_complexity() == variant.syntactic_complexity()
    for module in modules:
        feature_groups = (
            module.relation_features(),
            module.boolean_features(),
            module.numerical_features(),
        )
        assert module.syntactic_complexity() == sum(
            feature.syntactic_complexity() for feature_group in feature_groups for feature in feature_group
        )
    memory_transitions = modules[3].memory_transitions()
    assert len(memory_transitions) > 0
    first_transition = memory_transitions[0]
    assert len(first_transition) > 0
    first_rule = first_transition[0].variant()
    assert isinstance(first_rule, policy.RuleLoad)
    assert first_rule.source() is not None
    assert first_rule.target() is not None
    assert first_rule.feature().symbol() == "L_load"

    created_modules = policy.ModuleFactory.create_bonet_et_al_icaps2024_modules(planning_domain, repository)
    assert [module.symbol().name() for module in created_modules] == [case["name"] for case in MODULE_FACTORY_CASES]
    assert (
        policy.ModuleFactory.create(policy.ModuleSpecification.ON_BONET_ET_AL_ICAPS2024, planning_domain, repository)
        .symbol()
        .name()
        == "on"
    )
    assert policy.ModuleFactory.create_on_bonet_et_al_icaps2024(planning_domain, repository).symbol().name() == "on"
    assert (
        policy.ModuleFactory.create_on_table_bonet_et_al_icaps2024(planning_domain, repository).symbol().name()
        == "on-table"
    )
    assert (
        policy.ModuleFactory.create_tower_bonet_et_al_icaps2024(planning_domain, repository).symbol().name() == "tower"
    )
    assert (
        policy.ModuleFactory.create_blocks_bonet_et_al_icaps2024(planning_domain, repository).symbol().name()
        == "blocks"
    )

    formatted_on = str(modules[0])
    reparsed_on = policy.parse_module(formatted_on, planning_domain, repository)

    assert reparsed_on.symbol().name() == "on"
    assert len(reparsed_on.relation_features()) == len(modules[0].relation_features())
    assert len(reparsed_on.boolean_features()) == len(modules[0].boolean_features())
    assert str(reparsed_on) == formatted_on

    program = policy.ModuleFactory.create_bonet_et_al_icaps2024_program(planning_domain, repository)
    assert program.entry_mod().symbol().name() == PROGRAM_FACTORY_CASE["entry"]
    assert [module.symbol().name() for module in program.modules()] == PROGRAM_FACTORY_CASE["modules"]
    assert program.syntactic_complexity() == PROGRAM_FACTORY_CASE["syntactic_complexity"]

    formatted_program = str(program)
    assert MODULE_FACTORY_CONTROL_FRAGMENT in formatted_program

    reparsed_program = policy.parse_program(formatted_program, planning_domain, repository)
    assert reparsed_program.entry_mod().symbol().name() == "root"
    assert len(reparsed_program.modules()) == 5


def test_program_parser_reports_x3_syntax_position() -> None:
    planning_domain, repository = _repositories()
    source = "(:program (:entry root)"

    with pytest.raises(ParseError, match=r"Expected .* while parsing program") as raised:
        policy.parse_program(source, planning_domain, repository)

    assert "In line 1:" in str(raised.value)
    assert source in str(raised.value)
    assert "^_" in str(raised.value)
    assert raised.value.diagnostic.notes[0].message == "program starts here"


def test_module_parser_composes_description_logic_grammar_and_reports_symbolic_reference_position() -> None:
    planning_domain, repository = _repositories()
    source = read_fixture(
        "kr/policy/python/module_parser_composes_description_logic_grammar_and_reports_symbolic_reference_position/source.module"
    )

    with pytest.raises(UndefinedSymbolError, match=r"Undefined relation argument: missing") as raised:
        policy.parse_module(source, planning_domain, repository)

    _assert_diagnostic_at(raised.value, source, "missing")


def test_module_parser_reports_malformed_nested_constructor_position() -> None:
    planning_domain, repository = _repositories()
    source = read_fixture("kr/policy/python/module_parser_reports_malformed_nested_constructor_position/source.module")

    with pytest.raises(ParseError) as raised:
        policy.parse_module(source, planning_domain, repository)

    _assert_diagnostic_at(raised.value, source, "(not_a_constructor)")


def test_load_rules_require_named_features_of_the_matching_arity() -> None:
    planning_domain, repository = _repositories()

    def module(features: str, feature: str) -> str:
        return read_fixture(
            "kr/policy/python/load_rules_require_named_features_of_the_matching_category/load.module"
        ).format(features=features, feature=feature)

    inline = module("", "(c_top)")
    with pytest.raises(ParseError) as inline_error:
        policy.parse_module(inline, planning_domain, repository)
    _assert_diagnostic_at(inline_error.value, inline, "(c_top)")

    wrong_arity = module("(:relation (:symbol shared) (:expression (r_universal)))", "shared ")
    with pytest.raises(ArityMismatchError, match=r"register r0") as arity_error:
        policy.parse_module(wrong_arity, planning_domain, repository)
    _assert_diagnostic_at(arity_error.value, wrong_arity, "(:register r0)")


@pytest.mark.parametrize("arity", [0, 1, 2, 3])
def test_module_parser_accepts_more_than_four_registers(arity: int) -> None:
    planning_domain, repository = _repositories()
    source = read_fixture("kr/policy/python/module_parser_reports_fifth_register_position/source.module").replace(
        " 1)", f" {arity})"
    )

    module = policy.parse_module(source, planning_domain, repository)
    assert [register.arity() for register in module.registers()] == [arity] * 5


def test_parser_exception_hierarchy_matches_cpp_categories() -> None:
    assert issubclass(ParseError, SemanticError)
    assert issubclass(UndefinedSymbolError, SemanticError)
    assert issubclass(DuplicateDefinitionError, SemanticError)
    assert issubclass(ArityMismatchError, SemanticError)
    assert issubclass(InvalidExpressionError, SemanticError)
    assert not issubclass(SemanticError, RuntimeError)


def test_program_parser_rejects_invalid_wiring() -> None:
    planning_domain, repository = _repositories()

    with pytest.raises(DuplicateDefinitionError):
        policy.parse_program(
            read_fixture("kr/policy/executor/program_parser_rejects_invalid_program_wiring/case_3.program"),
            planning_domain,
            repository,
        )
    with pytest.raises(UndefinedSymbolError):
        policy.parse_program(
            read_fixture("kr/policy/python/program_parser_rejects_invalid_wiring/root.program"),
            planning_domain,
            repository,
        )

    with pytest.raises(InvalidExpressionError, match="argument signature"):
        policy.parse_program(
            read_fixture("kr/policy/python/program_parser_rejects_invalid_wiring/caller.program"),
            planning_domain,
            repository,
        )

    with pytest.raises(UndefinedSymbolError, match=r"Undefined module: missing"):
        policy.parse_program(
            read_fixture("kr/policy/executor/program_parser_rejects_invalid_program_wiring/case_2.program"),
            planning_domain,
            repository,
        )

    with pytest.raises(UndefinedSymbolError, match=r"Undefined memory state: missing"):
        policy.parse_program(
            read_fixture("kr/policy/python/program_parser_rejects_invalid_wiring/bad_memory.program"),
            planning_domain,
            repository,
        )

    with pytest.raises(UndefinedSymbolError, match=r"Undefined register: r1"):
        policy.parse_program(
            read_fixture("kr/policy/python/program_parser_rejects_invalid_wiring/bad_register.program"),
            planning_domain,
            repository,
        )

    with pytest.raises(UndefinedSymbolError, match=r"Undefined feature: missing"):
        policy.parse_program(
            read_fixture("kr/policy/python/program_parser_rejects_invalid_wiring/bad_feature.program"),
            planning_domain,
            repository,
        )


def test_empty_module_factory_uses_policy_repositories() -> None:
    planning_domain, repository = _repositories()

    module = policy.ModuleFactory.create_empty(repository)
    reparsed = policy.parse_module(str(module), planning_domain, repository)

    assert module.symbol().name() == "empty"
    assert reparsed.symbol().name() == "empty"
    assert module.syntactic_complexity() == 0
    assert reparsed.syntactic_complexity() == 0


@pytest.mark.parametrize("universal", [False, True])
def test_paper_program_requires_structural_termination(universal: bool) -> None:
    task_context, planning_domain, _ground_task = _ground_context_and_domain()
    program = policy.ModuleFactory.create_bonet_et_al_icaps2024_program(
        planning_domain,
        task_context.domain_context.policy_repository,
    )
    assert not policy.structural_termination(program).is_terminating()
    options = policy.GroundProgramSearchOptions()
    options.universal = universal
    with pytest.raises(ValueError, match=r"^policy find_solution requires a structurally terminating program\.$"):
        policy.find_ground_solution(task_context, program, options)


def test_terminating_program_executes_and_proves_from_python() -> None:
    task_context, planning_domain, program = _terminating_context_and_program()
    assert policy.structural_termination(program).is_terminating()

    search_options = policy.GroundProgramSearchOptions()
    assert search_options.max_num_states > 0
    assert search_options.max_time is None
    assert search_options.universal is False
    assert search_options.classifier is None

    search_result = policy.find_ground_solution(task_context, program, search_options)
    assert search_result.status == ProofStatus.SUCCESS
    assert search_result.is_successful()
    assert isinstance(search_result.plan, GroundPackedPlan)
    assert search_result.plan.length() == 2
    assert search_result.statistics.choice_depth == 0

    classifier_repository = task_context.domain_context.classifier_repository
    classifier = parse_classifier(
        read_fixture("kr/classifier/always.classifier"), planning_domain, classifier_repository
    )
    classified_options = policy.GroundProgramSearchOptions()
    classified_options.classifier = classifier
    lifted_options = policy.LiftedProgramSearchOptions()
    assert lifted_options.classifier is None
    lifted_options.classifier = classifier
    assert lifted_options.classifier.index() == classifier.index()

    del classifier, classifier_repository
    gc.collect()
    classified_result = policy.find_ground_solution(task_context, program, classified_options)
    assert classified_result.status == ProofStatus.FAILURE
    assert classified_result.graph.num_vertices == 1
    assert classified_result.graph.num_edges == 0
    assert len(classified_result.deadend_states) == 1
    assert classified_result.open_states == []
    classified_label = classified_result.graph.vertex_value(classified_result.deadend_states[0])
    assert not classified_label.is_goal
    assert not classified_label.is_alive
    assert classified_label.is_unsolvable
    assert classified_result.statistics.choice_depth == 0

    proof_options = policy.GroundProgramSearchOptions()
    proof_options.universal = True
    proof = policy.find_ground_solution(task_context, program, proof_options)
    assert proof.status == ProofStatus.SUCCESS
    assert proof.is_successful()
    assert proof.graph.num_vertices == search_result.graph.num_vertices
    vertex = next(iter(proof.graph.vertices()))
    assert isinstance(proof.graph.neighbours(vertex), list)
    edge = next(iter(range(proof.graph.num_edges)))
    assert proof.graph.source(edge) in proof.graph.vertices()
    assert proof.graph.target(edge) in proof.graph.vertices()
    assert edge in list(proof.graph.out_edges(proof.graph.source(edge)))
    edge_label = proof.graph.edge_value(edge)
    assert policy.ProgramProofEdgeLabelData is policy.ProgramProofEdgeLabelData
    assert isinstance(edge_label, policy.ProgramProofEdgeLabelData)
    if edge_label.action is not None:
        assert isinstance(edge_label.action, RowActionVariantLifted)
    vertex_label = proof.graph.vertex_value(vertex)
    assert vertex_label.program_state.module_state().memory_state() is not None
    frame = vertex_label.program_state.module_state()
    assert len(frame.registers().values()) == sum(1 + register.arity() for register in frame.mod().registers())
    assert len(proof.deadend_states) == 0
    assert len(proof.open_states) == 0


@pytest.mark.parametrize(
    "mode", [policy.StateMemorization.NONE, policy.StateMemorization.CHOICE, policy.StateMemorization.ALL]
)
def test_packed_solution_plan_owns_states_after_result_release(mode: policy.StateMemorization) -> None:
    def solve() -> tuple[GroundPackedPlan, str, str]:
        task_context, _planning_domain, program = _terminating_context_and_program()
        options = policy.GroundProgramSearchOptions()
        options.state_memorization = mode
        result = policy.find_ground_solution(task_context, program, options)
        assert result.is_successful()
        plan = result.plan
        assert isinstance(plan, GroundPackedPlan)
        return plan, str(plan), str(plan.successors()[-1].node().state().unpack())

    plan, text, final_state_text = solve()
    gc.collect()
    assert plan.length() == 2
    assert str(plan) == text
    assert str(plan.successors()[-1].node().state().unpack()) == final_state_text


@pytest.mark.parametrize("case", EXECUTION_CASES, ids=[case["name"] for case in EXECUTION_CASES])
def test_executor_fixture(case: ExecutionFixture) -> None:
    task_context, planning_domain, _ground_task = _ground_context_and_domain()
    program = policy.parse_program(
        read_fixture(case["program_file"]), planning_domain, task_context.domain_context.policy_repository
    )
    options = policy.GroundProgramSearchOptions()
    options.universal = case["universal"]

    if case["name"] == "load_deadend":
        with pytest.raises(ValueError, match=r"^policy find_solution requires a structurally terminating program\.$"):
            policy.find_ground_solution(task_context, program, options)
        return

    outcome = cast("ExecutionOutcomeFixture", case)
    result = policy.find_ground_solution(task_context, program, options)

    expected_status = {
        "success": ProofStatus.SUCCESS,
        "failure": ProofStatus.FAILURE,
        "out_of_time": ProofStatus.OUT_OF_TIME,
        "out_of_states": ProofStatus.OUT_OF_STATES,
    }[outcome["status"]]
    assert result.status == expected_status
    assert result.graph.num_vertices == outcome["num_vertices"]
    assert result.graph.num_edges == outcome["num_edges"]
    assert len(result.deadend_states) == outcome["num_deadends"]
    assert bool(result.open_states) == outcome["has_open_states"]
    for vertex in result.deadend_states:
        assert result.graph.vertex_value(vertex).is_unsolvable


def test_program_parser_rejects_missing_action() -> None:
    task_context, planning_domain, _ground_task = _ground_context_and_domain()
    with pytest.raises(
        UndefinedSymbolError,
        match=rf"Undefined action in domain '{planning_domain.domain().name()}': missing-action",
    ):
        policy.parse_program(
            read_fixture("kr/policy/execution/missing_action.program"),
            planning_domain,
            task_context.domain_context.policy_repository,
        )


def test_lifted_executor_binding_reports_failure_status() -> None:
    planning_task, planning_domain = _planning_task_and_domain()
    execution_context = ExecutionContext(1)
    lifted_task = Task(planning_task)
    search_context = LiftedTaskSearchContext(lifted_task, execution_context)
    task_context = LiftedTaskContext(DomainContext(planning_domain), search_context)
    _description_logic_repository = (
        task_context.domain_context.policy_repository.features_repository().description_logic_repository()
    )
    repository = task_context.domain_context.policy_repository

    program = policy.parse_program(read_fixture("kr/policy/execution/empty.program"), planning_domain, repository)
    options = policy.LiftedProgramSearchOptions()
    options.universal = True

    result = policy.find_lifted_solution(task_context, program, options)

    assert result.status == ProofStatus.FAILURE
    assert not result.is_successful()
    assert result.statistics.choice_depth == 0


_SUCCESSOR_CALLBACK_PROGRAM = """(:program (:entry main)
      (:module (:symbol main) (:arguments) (:registers)
        (:entry source) (:memory source target)
        (:features (:numerical (:symbol Free) (:expression (n_count (q_atomic_state "free")))))
        (:rules (:rule (:symbol pick) (:expression (:source-memory source) (:target-memory target)
          (:policy (:conditions) (:effects (decreases Free))))))))"""


def _transition(step: ExecutionStep) -> StateGraphEdgeLabelData:
    transition = step.state_transition
    assert transition is not None
    return transition


def _check_ground_successor_callbacks() -> None:
    directory = data_root() / "classical" / "tests" / "gripper"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    planning_task = parser.parse_task(directory / "test-1.pddl", ParserOptions())
    planning_domain = parser.domain()
    execution_context = ExecutionContext(1)
    lifted_task = Task(planning_task)
    task = lifted_task.instantiate_ground_task(execution_context, GroundTaskInstantiationOptions()).task
    assert task is not None
    search = GroundTaskSearchContext(task, execution_context)
    context = GroundTaskContext(DomainContext(planning_domain), search)
    program = policy.parse_program(
        _SUCCESSOR_CALLBACK_PROGRAM, planning_domain, context.domain_context.policy_repository
    )
    expander = policy.GroundSuccessorExpander(context, program)
    node = search.state_repository.initial_node(search.axiom_evaluator)
    initial = expander.initial_state(node.state().unpack())
    statistics = policy.ProgramSearchStatistics()
    actual: list[policy.GroundProgramExecutionStep] = []

    def emit(outcome: Outcome) -> bool:
        assert isinstance(outcome, policy.GroundProgramExecutionStep)
        actual.append(outcome)
        return True

    assert not expander.for_each_successor(initial, statistics, emit, lambda: True)
    assert actual == []
    assert statistics.num_generated == statistics.num_expanded == 0

    def first(outcome: Outcome) -> bool:
        assert isinstance(outcome, policy.GroundProgramExecutionStep)
        actual.append(outcome)
        return False

    assert not expander.for_each_successor(initial, statistics, first, lambda: False)
    assert len(actual) == statistics.num_generated == 1
    actual.clear()
    assert expander.for_each_successor(initial, statistics, emit, lambda: False)
    assert len(actual) > 1
    assert statistics.num_generated == len(actual) + 1
    assert statistics.num_expanded == 0
    expected = (
        planning_module(search)
        .deterministic.Environment(search.successor_generator, search.state_repository, search.axiom_evaluator)
        .successors(node)
    )
    assert Counter((_transition(step).action, step.target.state().index()) for step in actual) == Counter(
        (step.label().variant().binding(), step.node().state().pack().index())
        for step in expected
        if expander.matching_rule(initial, step) is not None
    )
    retained = actual[0]
    signature = (str(_transition(retained).action), str(retained.target.state().unpack()))
    actual.clear()
    del expected, node, initial, expander, program, context, search, task, lifted_task
    del planning_task, planning_domain, execution_context, parser
    gc.collect()

    assert (
        str(_transition(retained).action),
        str(retained.target.state().unpack()),
    ) == signature
    successor = retained.planning_successor
    assert successor is not None
    assert successor.node().state().unpack() == retained.target.state().unpack()


def _check_lifted_successor_callbacks() -> None:
    directory = data_root() / "classical" / "tests" / "gripper"
    parser = Parser(directory / "domain.pddl", ParserOptions())
    planning_task = parser.parse_task(directory / "test-1.pddl", ParserOptions())
    planning_domain = parser.domain()
    execution_context = ExecutionContext(1)
    lifted_task = Task(planning_task)
    task = lifted_task
    search = LiftedTaskSearchContext(task, execution_context)
    context = LiftedTaskContext(DomainContext(planning_domain), search)
    program = policy.parse_program(
        _SUCCESSOR_CALLBACK_PROGRAM, planning_domain, context.domain_context.policy_repository
    )
    expander = policy.LiftedSuccessorExpander(context, program)
    node = search.state_repository.initial_node(search.axiom_evaluator)
    initial = expander.initial_state(node.state().unpack())
    statistics = policy.ProgramSearchStatistics()
    actual: list[policy.LiftedProgramExecutionStep] = []

    def emit(outcome: Outcome) -> bool:
        assert isinstance(outcome, policy.LiftedProgramExecutionStep)
        actual.append(outcome)
        return True

    assert not expander.for_each_successor(initial, statistics, emit, lambda: True)
    assert actual == []
    assert statistics.num_generated == statistics.num_expanded == 0

    def first(outcome: Outcome) -> bool:
        assert isinstance(outcome, policy.LiftedProgramExecutionStep)
        actual.append(outcome)
        return False

    assert not expander.for_each_successor(initial, statistics, first, lambda: False)
    assert len(actual) == statistics.num_generated == 1
    actual.clear()
    assert expander.for_each_successor(initial, statistics, emit, lambda: False)
    assert len(actual) > 1
    assert statistics.num_generated == len(actual) + 1
    assert statistics.num_expanded == 0
    expected = (
        planning_module(search)
        .deterministic.Environment(search.successor_generator, search.state_repository, search.axiom_evaluator)
        .successors(node)
    )
    # A successor's lifted binding is a builder (not interned): bindings compared by their text.
    assert Counter((str(_transition(step).action), step.target.state().index()) for step in actual) == Counter(
        (str(step.label().variant().binding()), step.node().state().pack().index())
        for step in expected
        if expander.matching_rule(initial, step) is not None
    )
    retained = actual[0]
    signature = (str(_transition(retained).action), str(retained.target.state().unpack()))
    actual.clear()
    del expected, node, initial, expander, program, context, search, task, lifted_task
    del planning_task, planning_domain, execution_context, parser
    gc.collect()

    assert (
        str(_transition(retained).action),
        str(retained.target.state().unpack()),
    ) == signature
    successor = retained.planning_successor
    assert successor is not None
    assert successor.node().state().unpack() == retained.target.state().unpack()


@pytest.mark.parametrize("kind", ["ground", "lifted"])
def test_successor_callbacks_stop_and_own_their_native_steps(kind: str) -> None:
    if kind == "ground":
        _check_ground_successor_callbacks()
    else:
        _check_lifted_successor_callbacks()


def test_ground_execution_views_own_their_task_and_program_contexts() -> None:
    task_context, planning_domain, _ground_task = _ground_context_and_domain()
    description_logic_repository = (
        task_context.domain_context.policy_repository.features_repository().description_logic_repository()
    )
    repository = task_context.domain_context.policy_repository
    program = policy.ModuleFactory.create_bonet_et_al_icaps2024_program(planning_domain, repository)

    expander = policy.GroundSuccessorExpander(task_context, program)
    search = task_context.search_context
    initial = expander.initial_state(search.state_repository.initial_node(search.axiom_evaluator).state().unpack())
    duplicate_initial = expander.initial_state(
        search.state_repository.initial_node(search.axiom_evaluator).state().unpack()
    )
    assert isinstance(initial, policy.ProgramStateGround)
    assert initial.call_stack() is None
    assert isinstance(initial.module_state(), policy.ModuleState)
    assert isinstance(initial.module_state().registers(), RowSchema)
    assert isinstance(initial.module_state().arguments(), RowSchema)
    assert initial.module_state().arguments().values() == []
    assert initial == duplicate_initial
    assert initial.module_state() == duplicate_initial.module_state()
    assert initial.module_state().registers() == duplicate_initial.module_state().registers()
    assert initial.module_state().arguments() == duplicate_initial.module_state().arguments()
    assert len({initial, duplicate_initial}) == 1

    steps = collect_steps(expander, initial)
    assert steps
    assert isinstance(steps[0], policy.GroundProgramExecutionStep)
    target = steps[0].target

    del steps, duplicate_initial, initial, expander, program, repository, description_logic_repository, task_context
    gc.collect()

    assert target.state() is not None
    assert target.module_state().mod() is not None
    del target
    gc.collect()


@pytest.mark.parametrize(
    "mode", [policy.StateMemorization.NONE, policy.StateMemorization.CHOICE, policy.StateMemorization.ALL]
)
def test_lifted_execution_views_and_proof_labels_survive_owner_destruction(mode: policy.StateMemorization) -> None:
    planning_task, planning_domain = _planning_task_and_domain()
    execution_context = ExecutionContext(1)
    lifted_task = Task(planning_task)
    search_context = LiftedTaskSearchContext(lifted_task, execution_context)
    task_context = LiftedTaskContext(DomainContext(planning_domain), search_context)
    description_logic_repository = (
        task_context.domain_context.policy_repository.features_repository().description_logic_repository()
    )
    repository = task_context.domain_context.policy_repository
    program = policy.parse_program(read_fixture("kr/policy/execution/empty.program"), planning_domain, repository)

    expander = policy.LiftedSuccessorExpander(task_context, program)
    initial = expander.initial_state(
        search_context.state_repository.initial_node(search_context.axiom_evaluator).state().unpack()
    )
    assert isinstance(initial, policy.ProgramStateLifted)
    assert initial.call_stack() is None
    assert isinstance(initial.module_state(), policy.ModuleState)

    options = policy.LiftedProgramSearchOptions()
    options.universal = True
    options.state_memorization = mode
    result = policy.find_lifted_solution(task_context, program, options)
    vertex = next(iter(result.graph.vertices()))
    label = result.graph.vertex_value(vertex)
    assert isinstance(label, policy.ProgramProofVertexLabelLiftedData)

    del (
        result,
        expander,
        initial,
        program,
        repository,
        description_logic_repository,
        task_context,
        search_context,
        lifted_task,
    )
    gc.collect()

    assert label.program_state.state() is not None
    assert label.program_state.module_state().memory_state() is not None
