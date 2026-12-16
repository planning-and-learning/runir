# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import re
from typing import NotRequired, TypedDict, cast

import pytest
from fixture_utils import load_fixture, read_fixture
from pytyr.formalism import PlanningDomain

from pyrunir.datasets import GroundTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, SemanticError, policy
from pyrunir.kr.description_logic import semantics
from pyrunir.kr.classifier import classify
from pyrunir.kr.features import FeatureBoolean, GroundStateContext
from pyrunir.kr.arithmetic.adaptors import ArithmeticFeatureBoolean
from pyrunir.kr.measures.adaptors import MeasureFeatureBoolean
from pyrunir.kr.propositional.adaptors import PropositionalFeatureBoolean
from pyrunir.kr.classifier import parse_classifier


class ClassifierFixture(TypedDict):
    name: str
    file: str
    valid: bool
    symbol: NotRequired[str]
    error: NotRequired[str]


_SUITE = load_fixture("kr/classifier/classifier.json")
CASES = cast("list[ClassifierFixture]", _SUITE["cases"])


@pytest.mark.parametrize("case", CASES, ids=[case["name"] for case in CASES])
def test_classifier_fixture(
    case: ClassifierFixture,
    gripper_planning_domain: PlanningDomain,
) -> None:
    domain_context = DomainContext(gripper_planning_domain)
    description = read_fixture(case["file"])

    if case["valid"]:
        symbol = case.get("symbol")
        assert isinstance(symbol, str)
        classifier = parse_classifier(description, gripper_planning_domain, domain_context.policy_repository)
        assert classifier.symbol() == symbol
        for feature in classifier.features():
            assert isinstance(feature, FeatureBoolean)
            concrete = feature.variant()
            # The fixtures' features are b_nonempty (a measure), or a propositional or arithmetic expression over features.
            assert isinstance(concrete, (MeasureFeatureBoolean, PropositionalFeatureBoolean, ArithmeticFeatureBoolean))
        for clause in classifier.clauses():
            for literal in clause.literals():
                assert isinstance(literal.feature(), FeatureBoolean)
        assert str(parse_classifier(str(classifier), gripper_planning_domain, domain_context.policy_repository)) == str(
            classifier
        )
    else:
        error = case.get("error")
        assert isinstance(error, str)
        with pytest.raises(SemanticError, match=re.escape(error)):
            parse_classifier(description, gripper_planning_domain, domain_context.policy_repository)


def test_classifier_and_features_use_the_context_cache(
    gripper_planning_domain: PlanningDomain,
    ground_gripper_search_context: GroundTaskSearchContext,
) -> None:
    domain = DomainContext(gripper_planning_domain)
    task = GroundTaskContext(domain, ground_gripper_search_context)
    state = ground_gripper_search_context.state_repository.initial_state(ground_gripper_search_context.axiom_evaluator)
    storage = semantics.EvaluationStorage(task.description_logic_denotation_repository)
    context = GroundStateContext(semantics.GroundStateEvaluationContext(state, task.description_logic_builder, storage))
    classifier = parse_classifier(
        read_fixture("kr/classifier/always.classifier"), gripper_planning_domain, domain.policy_repository
    )
    feature = classifier.features()[0]

    assert classify(classifier, context) is True
    assert policy.evaluate(feature, context).value() is True
    # Resetting the storage drops the values a context's states refer to: evaluate in a new context.
    storage.reset_all()
    context = GroundStateContext(semantics.GroundStateEvaluationContext(state, task.description_logic_builder, storage))
    assert classify(classifier, context) is True
