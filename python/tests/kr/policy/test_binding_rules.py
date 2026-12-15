# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

from collections.abc import Sequence
from typing import TypeAlias

import pytest
from pytyr.formalism import PlanningDomain
from pyyggdrasil.serialization import Dictionaries

from pyrunir.kr import DomainContext
from pyrunir.kr import features
from pyrunir.kr import policy
from pyrunir.kr.policy import parse_module

BindingRule: TypeAlias = policy.RuleLoadConcept | policy.RuleLoadRole | policy.RuleChooseConcept | policy.RuleChooseRole
BindingRuleData: TypeAlias = (
    policy.RuleLoadConceptData | policy.RuleLoadRoleData | policy.RuleChooseConceptData | policy.RuleChooseRoleData
)
EffectIndex: TypeAlias = (
    policy.ConcreteEffectBooleanPositiveIndex
    | policy.ConcreteEffectBooleanNegativeIndex
    | policy.ConcreteEffectBooleanUnchangedIndex
    | policy.ConcreteEffectNumericalIncreasesIndex
    | policy.ConcreteEffectNumericalDecreasesIndex
    | policy.ConcreteEffectNumericalUnchangedIndex
)
RULE_TYPES = {
    ("concept", "load"): policy.RuleLoadConcept,
    ("role", "load"): policy.RuleLoadRole,
    ("concept", "choose"): policy.RuleChooseConcept,
    ("role", "choose"): policy.RuleChooseRole,
}


def _set_common_fields(data: BindingRuleData, rule: BindingRule, effects: Sequence[EffectIndex] | None) -> None:
    """Copy the fields every binding rule shares; ``effects=None`` leaves the data's effects untouched."""
    data.source = rule.source().index()
    data.target = rule.target().index()
    data.conditions = [condition.index() for condition in rule.conditions()]
    if effects is not None:
        data.effects = effects


def _interns_to(
    repository: policy.Repository,
    rule: BindingRule,
    effects: Sequence[EffectIndex] | None,
    order: Sequence[policy.OrderTermIndex] | None = None,
) -> bool:
    """Rebuild ``rule``'s data with ``effects`` and ``order`` and report whether it interns to ``rule``."""
    if isinstance(rule, policy.RuleLoadConcept):
        concept_load = policy.RuleLoadConceptData()
        _set_common_fields(concept_load, rule, effects)
        concept_load.feature = rule.feature().index()
        concept_load.slot = rule.slot().index()
        return repository.insert(concept_load)[0] == rule
    if isinstance(rule, policy.RuleLoadRole):
        role_load = policy.RuleLoadRoleData()
        _set_common_fields(role_load, rule, effects)
        role_load.feature = rule.feature().index()
        role_load.slot = rule.slot().index()
        return repository.insert(role_load)[0] == rule
    if isinstance(rule, policy.RuleChooseConcept):
        concept_choose = policy.RuleChooseConceptData()
        _set_common_fields(concept_choose, rule, effects)
        concept_choose.feature = rule.feature().index()
        concept_choose.slot = rule.slot().index()
        if order is not None:
            concept_choose.order = order
        return repository.insert(concept_choose)[0] == rule
    role_choose = policy.RuleChooseRoleData()
    _set_common_fields(role_choose, rule, effects)
    role_choose.feature = rule.feature().index()
    role_choose.slot = rule.slot().index()
    if order is not None:
        role_choose.order = order
    return repository.insert(role_choose)[0] == rule


@pytest.mark.parametrize("kind", ["load", "choose"])
@pytest.mark.parametrize(("category", "expression"), [("concept", "c_top"), ("role", "r_universal")])
@pytest.mark.parametrize("effects", ["", "(:effects)", "(:effects (increases n))"])
def test_binding_rules_parse_construct_and_serialize(
    gripper_planning_domain: PlanningDomain, kind: str, category: str, expression: str, effects: str
) -> None:
    repository = DomainContext(gripper_planning_domain).policy_repository
    source = f"""(:module (:symbol bindings) (:arguments)
      (:registers (:{category} selected)) (:entry m0) (:memory m0 m1)
      (:features
        (:{category} (:symbol candidates) (:expression ({expression})))
        (:numerical (:symbol n) (:expression (n_count ({category[0]}_register selected)))))
      (:rules (:rule (:symbol bind) (:expression (:source-memory m0) (:target-memory m1)
        (:{kind} (:conditions) (:{category} candidates)
          (:register (:{category} selected)) {effects})))))"""
    module = parse_module(source, gripper_planning_domain, repository)
    variant = module.memory_transitions()[0][0]
    rule = variant.variant()
    rule_type = RULE_TYPES[category, kind]
    assert isinstance(rule, rule_type)
    assert len(rule.effects()) == int("increases" in effects)
    assert ("(:effects" in str(module)) == ("increases" in effects)
    assert str(parse_module(str(module), gripper_planning_domain, repository)) == str(module)

    assert _interns_to(repository, rule, [effect.index() for effect in rule.effects()])
    assert _interns_to(repository, rule, []) == (not rule.effects())

    assert list(rule_type.Fields.__members__) == [
        "source",
        "target",
        "conditions",
        "feature",
        "slot",
        "effects",
    ] + (["order"] if kind == "choose" else [])
    dictionaries = Dictionaries()
    dictionaries.register_table(policy.RuleVariant, "variants", "v")
    dictionaries.register_table(rule_type, "bindings", "r", fields=("source", "target", "effects"))
    dictionaries.register_table(policy.MemoryState, "memory", "m")
    dictionaries.register_table(
        policy.ConcreteEffectNumericalIncreases,
        "effects",
        "e",
        project=lambda effect: {"text": str(effect)},
    )
    assert dictionaries.serialize(variant) == "v0"
    assert dictionaries.table(policy.RuleVariant) == [{"symbol": "bind", "variant": "r0"}]
    assert dictionaries.table(rule_type) == [
        {
            "source": "m0",
            "target": "m1",
            "effects": [f"e{i}" for i in range(len(rule.effects()))],
        }
    ]
    effects_table = [{"text": str(effect)} for effect in rule.effects()]
    assert dictionaries.table(policy.ConcreteEffectNumericalIncreases) == effects_table


@pytest.mark.parametrize(("category", "expression"), [("concept", "c_top"), ("role", "r_universal")])
def test_choose_order_data_and_serialization(
    gripper_planning_domain: PlanningDomain, category: str, expression: str
) -> None:
    repository = DomainContext(gripper_planning_domain).policy_repository
    source = f"""(:module (:symbol ranked) (:arguments) (:registers (:{category} selected))
      (:entry a) (:memory a b)
      (:features (:{category} (:symbol candidates) (:expression ({expression})))
        (:boolean (:symbol flag) (:expression (b_nonempty (c_top))))
        (:numerical (:symbol n) (:expression (n_const 2))))
      (:rules (:rule (:symbol pick) (:expression (:source-memory a) (:target-memory b)
        (:choose (:conditions) (:{category} candidates) (:register (:{category} selected))
          (:order (max flag) (min n) (max flag)))))))"""
    module = parse_module(source, gripper_planning_domain, repository)
    rule = module.memory_transitions()[0][0].variant()
    assert isinstance(rule, (policy.RuleChooseConcept, policy.RuleChooseRole))
    terms = rule.order()
    assert terms[0].index() == terms[2].index()
    assert [t.direction() for t in terms] == [
        policy.OrderDirection.MAX,
        policy.OrderDirection.MIN,
        policy.OrderDirection.MAX,
    ]
    assert [t.feature().variant().symbol() for t in terms] == ["flag", "n", "flag"]
    assert str(parse_module(str(module), gripper_planning_domain, repository)) == str(module)
    values: list[policy.OrderTermIndex] = []
    for term in terms:
        value = policy.OrderTermData()
        value.direction, value.feature = term.direction(), term.feature().index()
        interned = repository.insert(value)[0]
        assert interned == term
        values.append(interned.index())
    assert _interns_to(repository, rule, None, values)
    assert not _interns_to(repository, rule, None, list(reversed(values[:2])))
    dictionaries = Dictionaries()
    dictionaries.register_table(
        features.FeatureBoolean,
        "booleans",
        "b",
        project=lambda f: {"symbol": f.variant().symbol()},
    )
    dictionaries.register_table(
        features.FeatureNumerical,
        "numericals",
        "n",
        project=lambda f: {"symbol": f.variant().symbol()},
    )
    dictionaries.register_table(policy.OrderTerm, "ordering", "o")
    dictionaries.register_table(type(rule), "rules", "r", fields=("order",))
    assert dictionaries.serialize(rule) == "r0"
    assert dictionaries.table(type(rule)) == [{"order": ["o0", "o1", "o0"]}]
    assert dictionaries.table(policy.OrderTerm) == [
        {"direction": "max", "feature": "b0"},
        {"direction": "min", "feature": "n0"},
    ]
