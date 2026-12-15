# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import gc
import sys
from collections.abc import Callable

import pytest
from fixture_utils import read_fixture
from pytyr.formalism import PlanningDomain

from pyrunir.kr.dl import ConstructorRepository as DlRepository
from pyrunir.kr import policy
from pyrunir.kr.policy import IncompleteStructuralTerminationStatus

TERMINATING_MODULE = read_fixture("kr/policy/dl/terminating.module")
NON_TERMINATING_MODULE = read_fixture("kr/policy/dl/non_terminating.module")
SEPARATED_BOOLEAN_RULES_MODULE = read_fixture("kr/policy/dl/separated_boolean.module")
PROJECTED_COMPONENTS_MODULE = read_fixture("kr/policy/dl/projected_components.module")


def _repository(planning_domain: PlanningDomain) -> policy.Repository:
    dl_repository = DlRepository(planning_domain)
    return policy.Repository(dl_repository)


@pytest.mark.parametrize("vertex_property", [False, True])
def test_counterexample_properties_keep_the_graph_alive(
    gripper_planning_domain: PlanningDomain, vertex_property: bool
) -> None:
    repository = _repository(gripper_planning_domain)
    module = policy.parse_module(NON_TERMINATING_MODULE, gripper_planning_domain, repository)
    result = policy.structural_termination(module)
    sieve_result = result.sieve_result
    assert sieve_result is not None
    graph = sieve_result.counterexample
    assert graph is not None
    references = sys.getrefcount(graph)
    read_property: Callable[[], str]
    if vertex_property:
        label = graph.vertex_value(next(iter(graph.vertices())))
        read_property = label.memory_state.name
    else:
        label = graph.edge_value(next(iter(range(graph.num_edges))))

        def read_edge_label() -> str:
            return str(label)

        read_property = read_edge_label
    assert sys.getrefcount(graph) > references
    expected = read_property()

    del graph, sieve_result, result, module
    gc.collect()

    assert read_property() == expected


def test_sieve_surviving_rule_uses_caller_owned_repository(gripper_planning_domain: PlanningDomain) -> None:
    repository = _repository(gripper_planning_domain)
    module = policy.parse_module(NON_TERMINATING_MODULE, gripper_planning_domain, repository)
    result = policy.structural_termination(module)
    sieve_result = result.sieve_result
    assert sieve_result is not None
    rule = sieve_result.surviving_rules[0]
    expected = str(rule)

    del sieve_result, result, module  # The caller retains the repository owning the rule data.
    gc.collect()

    assert str(rule) == expected


@pytest.mark.parametrize("use_incomplete_preprocessing", [False, True])
def test_empty_module_distinguishes_skipped_sieve_from_empty_sccs(
    gripper_planning_domain: PlanningDomain, use_incomplete_preprocessing: bool
) -> None:
    repository = _repository(gripper_planning_domain)
    module = policy.ModuleFactory.create_empty(repository)

    result = policy.structural_termination(module, use_incomplete_preprocessing=use_incomplete_preprocessing)

    assert result.is_terminating()
    if use_incomplete_preprocessing:
        assert result.incomplete_result is not None
        assert result.incomplete_result.is_terminating()
        assert result.sieve_result is None
    else:
        assert result.incomplete_result is None
        sieve_result = result.sieve_result
        assert isinstance(sieve_result, policy.ModuleSieveStructuralTerminationResult)
        assert sieve_result.is_terminating()
        assert sieve_result.counterexample is None
        assert sieve_result.scc_results == []
        assert sieve_result.surviving_rules == []


@pytest.mark.parametrize(("num_booleans", "num_numericals"), [(0, 64), (0, 65), (32, 32), (32, 33)])
@pytest.mark.parametrize("with_rule", [False, True])
def test_policy_structural_termination_feature_mask_boundary(
    gripper_planning_domain: PlanningDomain, num_booleans: int, num_numericals: int, with_rule: bool
) -> None:
    repository = _repository(gripper_planning_domain)
    features = (
        " ".join(f"(:boolean (:symbol b{i}) (:expression (b_nonempty (c_top))))" for i in range(num_booleans))
        + " "
        + " ".join(f"(:numerical (:symbol n{i}) (:expression (n_count (c_top))))" for i in range(num_numericals))
    )
    active = f"n{num_numericals - 1}"
    rule = (
        "".join(
            (
                "(:rule (:symbol keep) (:expression (:source-memory m0) (:target-memory m0) ",
                f"(:policy (:conditions (greater_zero {active})) (:effects (unchanged {active})))))",
            )
        )
        if with_rule
        else ""
    )
    module = policy.parse_module(
        "".join(
            (
                "(:module (:symbol boundary) (:arguments) (:registers) (:entry m0) (:memory m0) ",
                f"(:features {features}) (:rules {rule}))",
            )
        ),
        gripper_planning_domain,
        repository,
    )
    assert len(module.boolean_features()) == num_booleans
    assert len(module.numerical_features()) == num_numericals

    if num_booleans + num_numericals > 64:
        with pytest.raises(ValueError, match="64"):
            policy.incomplete_structural_termination(module)
        for preprocessing in (False, True):
            with pytest.raises(ValueError, match="64"):
                policy.structural_termination(module, use_incomplete_preprocessing=preprocessing)
        return

    assert policy.incomplete_structural_termination(module).is_terminating() == (not with_rule)
    for preprocessing in (False, True):
        result = policy.structural_termination(module, use_incomplete_preprocessing=preprocessing)
        assert result.is_terminating() == (not with_rule)
        if with_rule:
            sieve_result = result.sieve_result
            assert sieve_result is not None
            (scc_result,) = sieve_result.scc_results
            assert scc_result.booleans == []
            assert len(scc_result.numericals) == 1
            counterexample = sieve_result.counterexample
            assert counterexample is not None
            (vertex,) = [counterexample.vertex_value(index) for index in counterexample.vertices()]
            assert vertex.boolean_values == 0
            assert type(vertex.numerical_values) is int
            assert vertex.numerical_values == 1 << (num_numericals - 1)


@pytest.mark.parametrize(
    "effects",
    ["(increases n) (decreases n)", "(increases n) (unchanged n)", "(decreases n) (unchanged n)"],
)
def test_policy_structural_termination_rejects_conflicting_numerical_effects(
    gripper_planning_domain: PlanningDomain, effects: str
) -> None:
    repository = _repository(gripper_planning_domain)
    module = policy.parse_module(
        "".join(
            (
                "(:module (:symbol conflict) (:arguments) (:registers) (:entry m0) (:memory m0) ",
                "(:features (:numerical (:symbol n) (:expression (n_count (c_top))))) ",
                "(:rules (:rule (:symbol conflict) (:expression (:source-memory m0) (:target-memory m0) ",
                f"(:policy (:conditions) (:effects {effects}))))))",
            )
        ),
        gripper_planning_domain,
        repository,
    )

    with pytest.raises(ValueError, match="contradictory numerical effects"):
        policy.incomplete_structural_termination(module)
    for preprocessing in (False, True):
        with pytest.raises(ValueError, match="contradictory numerical effects"):
            policy.structural_termination(module, use_incomplete_preprocessing=preprocessing)


def test_policy_structural_termination_is_terminating(gripper_planning_domain: PlanningDomain) -> None:
    repository = _repository(gripper_planning_domain)
    module = policy.parse_module(TERMINATING_MODULE, gripper_planning_domain, repository)

    incomplete_result = policy.incomplete_structural_termination(module)
    result = policy.structural_termination(module)
    without_incomplete = policy.structural_termination(module, max_features=1, use_incomplete_preprocessing=False)

    assert result.is_terminating()
    assert len(module.boolean_features()) == 1
    assert result.incomplete_result is not None
    assert result.incomplete_result.status == incomplete_result.status
    assert incomplete_result.surviving_rules == []
    assert result.sieve_result is None
    assert without_incomplete.is_terminating()
    assert without_incomplete.incomplete_result is None
    sieve_result = without_incomplete.sieve_result
    assert sieve_result is not None
    assert sieve_result.is_terminating()
    assert sieve_result.counterexample is None
    assert sieve_result.surviving_rules == []
    (scc_result,) = sieve_result.scc_results
    assert isinstance(scc_result, policy.SccStructuralTerminationResult)
    assert scc_result.booleans == []
    assert [feature.index() for feature in scc_result.numericals] == [
        feature.index() for feature in module.numerical_features()
    ]


def test_policy_structural_termination_counterexample_spans_memory_states(gripper_planning_domain: PlanningDomain) -> None:
    repository = _repository(gripper_planning_domain)
    module = policy.parse_module(NON_TERMINATING_MODULE, gripper_planning_domain, repository)

    result = policy.structural_termination(module)
    booleans = module.boolean_features()
    numericals = module.numerical_features()
    assert not result.is_terminating()
    sieve_result = result.sieve_result
    assert sieve_result is not None
    assert not sieve_result.is_terminating()
    counterexample = sieve_result.counterexample
    assert counterexample is not None
    vertices = [counterexample.vertex_value(vertex) for vertex in counterexample.vertices()]
    assert {vertex.memory_state.name() for vertex in vertices} == {"m0", "m1"}
    assert vertices[0] == vertices[0]
    assert vertices[0] <= vertices[0]
    with pytest.raises(TypeError):
        hash(vertices[0])
    for vertex in vertices:
        assert 0 <= vertex.boolean_values < 1 << len(booleans)
        assert 0 <= vertex.numerical_values < 1 << len(numericals)

    edges = [counterexample.edge_value(edge) for edge in range(counterexample.num_edges)]
    assert len({edge.index() for edge in edges}) == 2
    cycle = [edge.id for edge in counterexample.find_cycle()]
    assert len(cycle) == 2
    assert len(set(cycle)) == 2
    for edge, next_edge in zip(cycle, cycle[1:] + cycle[:1], strict=True):
        assert counterexample.target(edge) == counterexample.source(next_edge)


@pytest.mark.parametrize("use_incomplete_preprocessing", [False, True])
def test_policy_structural_termination_lifts_projected_components(
    gripper_planning_domain: PlanningDomain, use_incomplete_preprocessing: bool
) -> None:
    repository = _repository(gripper_planning_domain)
    module = policy.parse_module(PROJECTED_COMPONENTS_MODULE, gripper_planning_domain, repository)

    result = policy.structural_termination(module, use_incomplete_preprocessing=use_incomplete_preprocessing)
    booleans = module.boolean_features()
    numericals = module.numerical_features()
    assert not result.is_terminating()
    sieve_result = result.sieve_result
    assert sieve_result is not None
    counterexample = sieve_result.counterexample
    assert counterexample is not None
    assert len(booleans) == 1
    assert len(numericals) == 2

    feature_sets = {
        (
            tuple(feature.index() for feature in scc_result.booleans),
            tuple(feature.index() for feature in scc_result.numericals),
        )
        for scc_result in sieve_result.scc_results
    }
    assert feature_sets == {
        ((booleans[0].index(),), ()),
        ((), (numericals[0].index(),)),
        ((), (numericals[1].index(),)),
    }

    vertices = [counterexample.vertex_value(vertex) for vertex in counterexample.vertices()]
    assert {vertex.memory_state.name() for vertex in vertices} == {"m0", "m1", "m2"}
    positive_n0 = False
    positive_n1 = False
    for vertex in vertices:
        assert 0 <= vertex.boolean_values < 1 << len(booleans)
        assert 0 <= vertex.numerical_values < 1 << len(numericals)
        if vertex.memory_state.name() == "m0":
            assert vertex.numerical_values == 0
        elif vertex.memory_state.name() == "m1":
            assert vertex.boolean_values == 0
            assert not (vertex.numerical_values & 1)
            positive_n1 |= bool(vertex.numerical_values & 2)
        else:
            assert vertex.boolean_values == 0
            assert not (vertex.numerical_values & 2)
            positive_n0 |= bool(vertex.numerical_values & 1)
    assert positive_n0
    assert positive_n1

    edges = [counterexample.edge_value(edge) for edge in range(counterexample.num_edges)]
    assert {edge.symbol() for edge in edges} == {"keep_n0", "keep_n1", "to_false", "to_true"}
    surviving_rules = sieve_result.surviving_rules
    surviving_rule_ids = {rule.index() for rule in surviving_rules}
    assert len(surviving_rules) == len(surviving_rule_ids) == 4
    assert surviving_rule_ids == {edge.index() for edge in edges}

    cycle = [edge.id for edge in counterexample.find_cycle()]
    assert cycle
    assert len(cycle) == len(set(cycle))
    assert set(cycle) <= set(range(counterexample.num_edges))
    for edge, next_edge in zip(cycle, cycle[1:] + cycle[:1], strict=True):
        assert counterexample.target(edge) == counterexample.source(next_edge)
    assert {counterexample.edge_value(edge).index() for edge in cycle} < surviving_rule_ids


def test_policy_incomplete_structural_termination_uses_memory_components(gripper_planning_domain: PlanningDomain) -> None:
    repository = _repository(gripper_planning_domain)
    module = policy.parse_module(SEPARATED_BOOLEAN_RULES_MODULE, gripper_planning_domain, repository)

    result = policy.incomplete_structural_termination(module)
    assert result.is_terminating()
    assert result.status == IncompleteStructuralTerminationStatus.TERMINATING
    assert len(module.boolean_features()) == 1
    assert module.numerical_features() == []
    assert result.surviving_rules == []

    global_result = policy.incomplete_structural_termination(module, use_memory_scc_scope=False)
    assert not global_result.is_terminating()
    assert len(global_result.surviving_rules) == 2

    combined_result = policy.structural_termination(module, use_memory_scc_scope=False)
    assert policy.structural_termination(module).is_terminating()
    assert combined_result.incomplete_result is not None
    assert len(combined_result.incomplete_result.surviving_rules) == 2
    assert combined_result.is_terminating()
    sieve_result = combined_result.sieve_result
    assert sieve_result is not None
    assert sieve_result.counterexample is None
    assert len(sieve_result.scc_results) == 2
    assert sieve_result.surviving_rules == []


def test_policy_incomplete_structural_termination_accepts_program(gripper_planning_domain: PlanningDomain) -> None:
    repository = _repository(gripper_planning_domain)
    program = policy.parse_program(
        read_fixture("kr/policy/dl/non_terminating.program"), gripper_planning_domain, repository
    )

    result = policy.incomplete_structural_termination(program)
    complete_result = policy.structural_termination(program, max_features=1, use_incomplete_preprocessing=False)
    assert not complete_result.is_terminating()
    assert not result.is_terminating()
    assert len(result.module_results) == 1
    assert result.recursive_call_rules == []
