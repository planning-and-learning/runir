# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import re
from typing import NotRequired, TypedDict, cast

import pytest
from fixture_utils import load_fixture, read_fixture
from pytyr.formalism import PlanningDomain

from pyrunir.datasets import GroundTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, SemanticError, policy
from pyrunir.kr.classifier import classify
from pyrunir.kr.features import FeatureBoolean, GroundEvaluator, evaluate
from pyrunir.kr.arithmetic.outputs import ArithmeticFeatureBoolean
from pyrunir.kr.measures.outputs import MeasureFeatureBoolean
from pyrunir.kr.propositional.outputs import PropositionalFeatureBoolean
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
        classifier = parse_classifier(description, gripper_planning_domain, domain_context.classifier_repository)
        assert classifier.symbol() == symbol
        for feature in classifier.features():
            assert isinstance(feature, FeatureBoolean)
            concrete = feature.variant()
            # The fixtures' features are b_nonempty (a measure), or a propositional or arithmetic expression over features.
            assert isinstance(concrete, (MeasureFeatureBoolean, PropositionalFeatureBoolean, ArithmeticFeatureBoolean))
        for clause in classifier.clauses():
            for literal in clause.literals():
                assert isinstance(literal.feature(), FeatureBoolean)
        assert str(parse_classifier(str(classifier), gripper_planning_domain, domain_context.classifier_repository)) == str(
            classifier
        )
    else:
        error = case.get("error")
        assert isinstance(error, str)
        with pytest.raises(SemanticError, match=re.escape(error)):
            parse_classifier(description, gripper_planning_domain, domain_context.classifier_repository)


def test_classifier_and_features_read_in_an_evaluator_context(
    gripper_planning_domain: PlanningDomain,
    ground_gripper_search_context: GroundTaskSearchContext,
) -> None:
    domain = DomainContext(gripper_planning_domain)
    task = GroundTaskContext(domain, ground_gripper_search_context)
    state = ground_gripper_search_context.state_repository.initial_state(ground_gripper_search_context.axiom_evaluator)
    evaluator = GroundEvaluator(task)
    context = evaluator.make_context(state)
    classifier = parse_classifier(
        read_fixture("kr/classifier/always.classifier"), gripper_planning_domain, domain.classifier_repository
    )
    feature = classifier.features()[0]

    assert classify(classifier, context) is True
    assert evaluate(feature, context) is True
    # Another context of the same state and scope reads the same.
    context = evaluator.make_context(state)
    assert classify(classifier, context) is True
