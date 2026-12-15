# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import json
import subprocess
import sys
from typing import TypeGuard

import pytest
from policy_execution_utils import collect_steps, initial_node
from fixture_utils import read_fixture
from pytyr import formalism
from pytyr.planning import ground
from pyyggdrasil.serialization import Dictionaries

from pyrunir.datasets import GroundTaskSearchContext, StateGraphEdgeLabelData
from pyrunir.kr import DomainContext, GroundTaskContext
from pyrunir.kr.dl import semantics
from pyrunir.kr import features
from pyrunir.kr import policy
from pyrunir.kr.policy import parse_module, parse_program


def _is_row(value: object) -> TypeGuard[dict[str, object]]:
    if not isinstance(value, dict):
        return False
    keys: list[object] = [*value]
    return all(isinstance(key, str) for key in keys)


def rows(value: object) -> list[dict[str, object]]:
    """Return a serialization table, checked to be a list of rows keyed by field name."""
    assert isinstance(value, list)
    items: list[object] = [*value]
    checked = [row for row in items if _is_row(row)]
    assert len(checked) == len(items)
    return checked


def test_fields_describe_native_layouts_without_instances() -> None:
    assert list(policy.RulePolicy.Fields.__members__) == ["source", "target", "conditions", "effects"]
    assert list(policy.RuleVariant.Fields.__members__) == ["symbol", "variant"]
    assert list(policy.ProgramProofEdgeLabelData.Fields.__members__) == ["action", "rule"]
    assert list(StateGraphEdgeLabelData.Fields.__members__) == ["action", "cost"]
    assert list(semantics.BooleanSemanticNonempty.Fields.__members__) == ["operand"]
    assert list(formalism.RowPredicateFluent.Fields.__members__) == ["relation", "values"]
    assert list(policy.ModuleState.Fields.__members__) == ["mod", "memory_state", "registers", "arguments", "histories"]
    assert list(policy.CallStack.Fields.__members__) == ["module_state", "rule", "values", "caller"]
    for program_state in (policy.ProgramStateGround, policy.ProgramStateLifted):
        assert list(program_state.Fields.__members__) == ["state", "module_state", "call_stack"]


def test_runir_preserves_tyr_field_enum_identity() -> None:
    subprocess.run(
        [
            sys.executable,
            "-c",
            """
from pytyr import formalism
fields = formalism.RowActionVariantLifted.Fields
import pyrunir
assert formalism.RowActionVariantLifted.Fields is fields
""",
        ],
        check=True,
    )


@pytest.mark.parametrize("native_type", ["Rule", "RowActionVariantLifted", "RowPredicateFluent"])
def test_matching_field_enums_are_accepted_by_their_library(native_type: str) -> None:
    dictionaries = Dictionaries()
    if native_type == "Rule":
        dictionaries.register_table(policy.RuleVariant, "selected", "s", fields=[policy.RuleVariant.Fields.symbol])
        assert dictionaries.table(policy.RuleVariant) == []
    elif native_type == "RowActionVariantLifted":
        dictionaries.register_table(
            formalism.RowActionVariantLifted, "selected", "s", fields=[formalism.RowActionVariantLifted.Fields.values]
        )
        assert dictionaries.table(formalism.RowActionVariantLifted) == []
    else:
        dictionaries.register_table(
            formalism.RowPredicateFluent,
            "selected",
            "s",
            fields=[formalism.RowPredicateFluent.Fields.relation],
        )
        assert dictionaries.table(formalism.RowPredicateFluent) == []


@pytest.mark.parametrize(("operand", "operand_tag"), [("c_top", "ConceptTag"), ("r_universal", "RoleTag")])
def test_nonempty_requires_registered_operands_or_an_explicit_text_projection(
    gripper_planning_domain: formalism.PlanningDomain, operand: str, operand_tag: str
) -> None:
    context = DomainContext(gripper_planning_domain)
    module = parse_module(
        "(:module (:symbol m) (:arguments) (:registers) (:entry s) (:memory s) "
        f"(:features (:boolean (:symbol b) (:expression (b_nonempty ({operand}))))) (:rules))",
        gripper_planning_domain,
        context.policy_repository,
    )
    (feature,) = module.boolean_features()
    dictionaries = Dictionaries()
    dictionaries.register_table(semantics.BooleanSemanticNonempty, "nonempty", "b")
    expression = feature.variant().feature()
    with pytest.raises(ValueError, match=r"^Unregistered serialization type: .*Constructor.*BooleanTag"):
        dictionaries.serialize(expression)

    dictionaries = Dictionaries()
    dictionaries.register_table(semantics.ConstructorBoolean, "booleans", "x")
    dictionaries.register_table(semantics.BooleanSemanticNonempty, "nonempty", "b")
    # The message names the operand's own kind, the one that is unregistered.
    with pytest.raises(ValueError, match=rf"^Unregistered serialization type: .*Constructor<[^>]*{operand_tag}>"):
        dictionaries.serialize(expression)

    dictionaries = Dictionaries()
    dictionaries.register_table(semantics.ConstructorBoolean, "booleans", "x")
    dictionaries.register_table(
        semantics.BooleanSemanticNonempty,
        "nonempty",
        "b",
        project=lambda nonempty: {"operand": str(nonempty.operand())},
    )
    assert dictionaries.serialize(expression) == "x0"
    assert dictionaries.table(semantics.ConstructorBoolean) == [{"variant": "b0", "is_static": True}]
    assert dictionaries.table(semantics.BooleanSemanticNonempty) == [{"operand": f"({operand})"}]


def test_rule_text_requires_an_explicit_projection(gripper_planning_domain: formalism.PlanningDomain) -> None:
    context = DomainContext(gripper_planning_domain)
    module = parse_module(
        read_fixture("kr/policy/dl/declared_features.module"),
        gripper_planning_domain,
        context.policy_repository,
    )
    ((rule,),) = module.memory_transitions()
    policy_rule = rule.variant()
    feature = module.numerical_features()[0].variant()
    dictionaries = Dictionaries()
    dictionaries.register_table(policy.RulePolicy, "rules", "r")
    with pytest.raises(ValueError, match=r"^Unregistered serialization type: .*Module"):
        dictionaries.serialize(module)

    dictionaries = Dictionaries()
    dictionaries.register_table(policy.RulePolicy, "rules", "r")
    with pytest.raises(ValueError, match=r"^Unregistered serialization type: .*MemoryState"):
        dictionaries.serialize(policy_rule)

    dictionaries = Dictionaries()
    dictionaries.register_table(
        policy.RulePolicy,
        "rules",
        "r",
        project=lambda value: {
            "source": value.source().name(),
            "target": value.target().name(),
            "conditions": [str(condition) for condition in value.conditions()],
            "effects": [str(effect) for effect in value.effects()],
        },
    )
    dictionaries.register_table(
        features.dl.ConcreteFeatureNumerical,
        "features",
        "f",
        project=lambda value: {"symbol": value.symbol(), "feature": str(value.feature())},
    )
    assert dictionaries.serialize(policy_rule) == "r0"
    assert list(rows(dictionaries.table(policy.RulePolicy))[0]) == list(policy.RulePolicy.Fields.__members__)
    assert dictionaries.table(policy.RulePolicy) == [
        {
            "source": "m0",
            "target": "m0",
            "conditions": [str(condition) for condition in policy_rule.conditions()],
            "effects": [str(effect) for effect in policy_rule.effects()],
        }
    ]
    assert dictionaries.table(features.dl.ConcreteFeatureNumerical) == []
    assert dictionaries.serialize(feature) == "f0"
    assert dictionaries.table(features.dl.ConcreteFeatureNumerical) == [
        {
            "symbol": feature.symbol(),
            "feature": str(feature.feature()),
        }
    ]

    selected = Dictionaries()
    selected.register_table(policy.RuleVariant, "rules", "r", fields=[policy.RuleVariant.Fields.symbol])
    assert selected.serialize(rule) == "r0"
    (row,) = rows(selected.table(policy.RuleVariant))
    assert row == {"symbol": rule.symbol()}


def test_runir_and_tyr_share_dictionary_references(ground_gripper_search_context: GroundTaskSearchContext) -> None:
    search = ground_gripper_search_context
    domain = search.task.formalism_task().domain()
    domain_context = DomainContext(domain)
    context = GroundTaskContext(domain_context, search)
    program = parse_program(
        read_fixture("kr/policy/dl/acyclic_calls.program"),
        domain,
        domain_context.policy_repository,
    )
    expander = policy.GroundSuccessorExpander(context, program)
    planning_state = initial_node(context).state()
    assert isinstance(planning_state, ground.StateBuilderView)
    initial = expander.initial_state(planning_state)
    (step,) = collect_steps(expander, initial)
    with pytest.raises(ValueError, match=r"^Unregistered serialization type: .*ProgramState.*GroundTag"):
        Dictionaries().serialize(initial)
    with pytest.raises(ValueError, match=r"^Unregistered serialization type: .*PlanningDomain"):
        Dictionaries().serialize(domain)

    dictionaries = Dictionaries()
    # A registered state is a record of its storages' keys: referenced here, its storages left out.
    dictionaries.register_table(ground.State, "states", "s", fields=())
    dictionaries.register_table(policy.ProgramStateGround, "program_states", "e")
    dictionaries.register_table(policy.ModuleState, "module_states", "z")
    dictionaries.register_table(policy.CallStack, "call_stacks", "c")
    dictionaries.register_table(policy.Histories, "histories", "h")
    dictionaries.register_table(policy.Module, "modules", "m", fields=())
    dictionaries.register_table(policy.MemoryState, "memory_states", "q", fields=())
    dictionaries.register_table(policy.RuleCall, "call_rules", "u", fields=())
    dictionaries.register_table(semantics.RegisterValues, "registers", "r")
    dictionaries.register_table(semantics.CallArguments, "arguments", "b")
    dictionaries.register_table(
        policy.Program,
        "programs",
        "p",
        project=lambda value: {
            "entry_mod": str(value.entry_mod()),
            "modules": [str(module) for module in value.modules()],
        },
    )

    assert dictionaries.serialize(initial) == "e0"
    assert dictionaries.serialize(initial.state()) == "s0"
    assert dictionaries.serialize(step.target) == "e1"
    assert dictionaries.serialize(initial) == "e0"
    first, second = rows(dictionaries.table(policy.ProgramStateGround))
    assert first == {"state": "s0", "module_state": "z0", "call_stack": None}
    assert second == {"state": "s0", "module_state": "z1", "call_stack": "c0"}
    assert initial.call_stack() is None
    assert dictionaries.serialize(initial.module_state()) == "z0"
    module_states = rows(dictionaries.table(policy.ModuleState))
    assert module_states[0] == {
        "mod": "m0",
        "memory_state": "q0",
        "registers": "r0",
        "arguments": "b0",
        "histories": "h0",
    }
    call_stack = step.target.call_stack()
    assert call_stack is not None
    assert dictionaries.table(policy.CallStack) == [
        {
            "module_state": dictionaries.serialize(call_stack.module_state()),
            "rule": "u0",
            "values": "b0",
            "caller": None,
        }
    ]
    assert dictionaries.table(semantics.RegisterValues) == [{"concept_values": [], "role_values": []}]
    assert dictionaries.table(semantics.CallArguments) == [
        {
            "concept_arguments": [],
            "role_arguments": [],
            "boolean_arguments": [],
            "numerical_arguments": [],
        }
    ]
    assert dictionaries.table(ground.State) == [{}]
    assert dictionaries.tables()["program_states"]["rows"] == [first, second]

    # A program state does not name its program (an input to the search): it is serialized on its own.
    assert dictionaries.serialize(program) == "p0"
    assert rows(dictionaries.table(policy.Program))[0]["modules"] == [str(module) for module in program.modules()]
    snapshot = dictionaries.tables()
    assert json.loads(json.dumps(snapshot)) == snapshot
    assert dictionaries.serialize(initial) == "e0"
    assert dictionaries.tables() == snapshot

    selected = Dictionaries()
    selected.register_table(ground.State, "states", "s")
    selected.register_table(
        policy.ProgramStateGround,
        "program_states",
        "e",
        fields=("call_stack", "module_state"),
    )
    selected.register_table(policy.ModuleState, "module_states", "z", fields=())
    selected.register_table(policy.CallStack, "call_stacks", "c", fields=())
    selected.register_table(policy.Program, "programs", "p")
    assert selected.serialize(initial) == "e0"
    (program_state,) = rows(selected.table(policy.ProgramStateGround))
    assert program_state == {"module_state": "z0", "call_stack": None}
    assert list(program_state) == ["module_state", "call_stack"]
    assert selected.table(ground.State) == []
    assert selected.table(policy.ModuleState) == [{}]
    assert selected.table(policy.CallStack) == []
    assert selected.table(policy.Program) == []

    def project(value: policy.ProgramStateGround) -> dict[str, object]:
        return {
            "planning_state": value.state(),
            "has_caller": value.call_stack() is not None,
        }

    projected = Dictionaries()
    projected.register_table(ground.State, "states", "s", fields=())
    projected.register_table(policy.ProgramStateGround, "program_states", "e", project=project)
    assert projected.serialize(initial) == "e0"
    assert projected.table(policy.ProgramStateGround) == [
        {
            "planning_state": "s0",
            "has_caller": False,
        }
    ]
    assert projected.serialize(initial.state()) == "s0"
    assert projected.table(ground.State) == [{}]

    reverse = Dictionaries()
    reverse.register_table(
        ground.State,
        "states",
        "s",
        project=lambda _state: {"program_state": initial},
    )
    reverse.register_table(
        policy.ProgramStateGround,
        "program_states",
        "e",
        project=lambda value: {"state": value.state()},
    )
    assert reverse.serialize(initial.state()) == "s0"
    assert reverse.table(ground.State) == [{"program_state": "e0"}]
    assert reverse.table(policy.ProgramStateGround) == [{"state": "s0"}]
    assert reverse.serialize(initial) == "e0"
