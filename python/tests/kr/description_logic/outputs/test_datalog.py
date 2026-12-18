# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import pytest
from pytyr.formalism import PlanningDomain

from pyrunir.kr import policy
from pyrunir.kr.policy import parse_module

MODULE = """
(:module (:symbol entry) (:arguments) (:registers) (:entry m0) (:memory m0)
  (:datalog
    (:rule (held ?b) (carry ?b ?g))
    (:rule (placed ?b) (goal at ?b ?r) (at ?b ?r)))
  (:features
    (:relation (:symbol held-set) (:head held))
    (:numerical (:symbol holding) (:expression (n_count (:relation held-set))))
    (:numerical (:symbol todo) (:expression
      (n_sub (n_count (q_input (b r) (q_atomic_goal "at" true))) (:numerical done))))
    (:relation (:symbol placed-set) (:head placed))
    (:numerical (:symbol done) (:expression (n_count (:relation placed-set)))))
  (:rules))
"""


def _repository(planning_domain: PlanningDomain) -> policy.Repository:
    return policy.Repository(planning_domain)


def test_heads_are_read_by_features(gripper_planning_domain: PlanningDomain) -> None:
    repository = _repository(gripper_planning_domain)
    module = parse_module(MODULE, gripper_planning_domain, repository)
    heads = [str(feature) for feature in module.relation_features()]
    assert any("(:head held)" in head for head in heads)
    assert any("(:head placed)" in head for head in heads)
    expressions = [str(feature) for feature in module.numerical_features()]
    assert any("(n_count (:relation held-set))" in expression for expression in expressions)
    assert any("(n_count (:relation placed-set))" in expression for expression in expressions)


def test_unknown_relation_is_rejected(gripper_planning_domain: PlanningDomain) -> None:
    repository = _repository(gripper_planning_domain)
    with pytest.raises(Exception, match="Undefined predicate: unknown"):
        parse_module(MODULE.replace("(carry ?b ?g)", "(unknown ?b)"), gripper_planning_domain, repository)


def test_heads_print_their_own_names(gripper_planning_domain: PlanningDomain) -> None:
    # Programs with the same rules but different head names must stay distinct in one repository.
    repository = _repository(gripper_planning_domain)
    for name in ("held", "carried"):
        module = parse_module(MODULE.replace("held", name), gripper_planning_domain, repository)
        heads = [str(feature) for feature in module.relation_features()]
        assert any(f"(:head {name})" in head for head in heads)
