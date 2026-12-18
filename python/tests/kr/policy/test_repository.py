# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

from collections.abc import Callable
from typing import Protocol, TypeVar

import pytest
from fixture_utils import read_fixture, record
from pytyr.formalism import PlanningDomain

from pyrunir.datasets import GroundTaskClass
from pyrunir.kr import DomainContext, features, policy
from pyrunir.kr.classifier import parse_classifier
from pyrunir.kr.measures.outputs import (
    MeasureFeatureBoolean,
    MeasureFeatureBooleanData,
    MeasureFeatureNumerical,
    MeasureFeatureNumericalData,
)


def test_policy_repository_constructs_programmatically(gripper_planning_domain: PlanningDomain) -> None:
    policy_repository = policy.Repository(gripper_planning_domain)
    memory_state_data = policy.MemoryStateData()
    memory_state_data.name = "m0"
    memory_state = policy_repository.insert(memory_state_data)[0]
    assert memory_state.name() == "m0"
    assert policy_repository.insert(memory_state_data)[0] == memory_state


def test_classifier_features_construct_programmatically(gripper_planning_domain: PlanningDomain) -> None:
    repository = DomainContext(gripper_planning_domain).classifier_repository
    classifier = parse_classifier(
        read_fixture("kr/classifier/positive.classifier"), gripper_planning_domain, repository
    )
    feature = classifier.features()[0]
    measure = feature.variant()
    assert isinstance(measure, MeasureFeatureBoolean)
    concrete_data = MeasureFeatureBooleanData()
    concrete_data.expression = measure.expression().index()
    concrete = repository.features_repository().measures_repository().insert(concrete_data)[0]
    assert concrete == measure
    data = features.FeatureBooleanData()
    data.variant = concrete.index()
    data.symbol = feature.symbol()
    assert repository.features_repository().insert(data)[0] == feature


_FEATURES = """(:features
      (:boolean (:symbol populated) (:expression (b_nonempty (c_top))))
      (:numerical (:symbol count) (:expression (n_count (c_top)))))"""
_MODULE = f"(:module (:symbol main) (:arguments) (:registers) (:entry m0) (:memory m0) {_FEATURES} (:rules)"

FeatureT = TypeVar("FeatureT")
FeatureT_co = TypeVar("FeatureT_co", covariant=True)


class _Observation(Protocol[FeatureT_co]):
    def feature(self) -> FeatureT_co: ...


def _check_observation(insert: Callable[[], tuple[_Observation[FeatureT], bool]], feature: FeatureT) -> None:
    """Check that the inserted observation refers to `feature` and that reinserting it returns the same view."""
    observation = insert()[0]
    assert observation.feature() == feature
    assert insert()[0] == observation


MeasureT = TypeVar("MeasureT", MeasureFeatureBoolean, MeasureFeatureNumerical)


def _measure(feature: features.FeatureBoolean | features.FeatureNumerical, kind: type[MeasureT]) -> MeasureT:
    """The measure feature that `feature` is."""
    variant = feature.variant()
    assert isinstance(variant, kind)
    return variant


def _check_policy(domain: PlanningDomain) -> None:
    repository = DomainContext(domain).policy_repository
    module = policy.parse_module(f"{_MODULE})", domain, repository)
    (boolean,) = module.boolean_features()
    (numerical,) = module.numerical_features()
    boolean_measure = _measure(boolean, MeasureFeatureBoolean)
    numerical_measure = _measure(numerical, MeasureFeatureNumerical)
    assert boolean_measure.operand() == _measure(boolean, MeasureFeatureBoolean).operand()
    concrete_boolean = (
        repository.features_repository()
        .measures_repository()
        .insert(
            record(
                MeasureFeatureBooleanData,
                expression=boolean_measure.expression().index(),
            )
        )[0]
    )
    assert concrete_boolean == boolean_measure
    assert (
        repository.features_repository().insert(
            record(features.FeatureBooleanData, variant=concrete_boolean.index(), symbol=boolean.symbol())
        )[0]
        == boolean
    )
    assert numerical_measure.operand() == _measure(numerical, MeasureFeatureNumerical).operand()
    concrete_numerical = (
        repository.features_repository()
        .measures_repository()
        .insert(
            record(
                MeasureFeatureNumericalData,
                expression=numerical_measure.expression().index(),
            )
        )[0]
    )
    assert concrete_numerical == numerical_measure
    assert (
        repository.features_repository().insert(
            record(features.FeatureNumericalData, variant=concrete_numerical.index(), symbol=numerical.symbol())
        )[0]
        == numerical
    )

    b, n = boolean.index(), numerical.index()
    _check_observation(
        lambda: repository.insert(record(policy.ConcreteConditionBooleanPositiveData, feature=b)), boolean
    )
    _check_observation(
        lambda: repository.insert(record(policy.ConcreteConditionBooleanNegativeData, feature=b)), boolean
    )
    _check_observation(
        lambda: repository.insert(record(policy.ConcreteConditionNumericalEqualZeroData, feature=n)), numerical
    )
    _check_observation(
        lambda: repository.insert(record(policy.ConcreteConditionNumericalGreaterZeroData, feature=n)), numerical
    )
    _check_observation(lambda: repository.insert(record(policy.ConcreteEffectBooleanPositiveData, feature=b)), boolean)
    _check_observation(lambda: repository.insert(record(policy.ConcreteEffectBooleanNegativeData, feature=b)), boolean)
    _check_observation(lambda: repository.insert(record(policy.ConcreteEffectBooleanUnchangedData, feature=b)), boolean)
    _check_observation(
        lambda: repository.insert(record(policy.ConcreteEffectNumericalIncreasesData, feature=n)), numerical
    )
    _check_observation(
        lambda: repository.insert(record(policy.ConcreteEffectNumericalDecreasesData, feature=n)), numerical
    )
    _check_observation(
        lambda: repository.insert(record(policy.ConcreteEffectNumericalUnchangedData, feature=n)), numerical
    )


def test_features_and_observations_have_consistent_accessors(gripper_planning_domain: PlanningDomain) -> None:
    _check_policy(gripper_planning_domain)


def test_policy_module_relation_features_and_program_modules_construct_programmatically(
    gripper_planning_domain: PlanningDomain,
) -> None:
    repository = DomainContext(gripper_planning_domain).policy_repository
    parsed_module = policy.parse_module(
        """(:module (:symbol main) (:arguments) (:registers) (:entry m0) (:memory m0)
          (:features (:relation (:symbol carrying) (:expression (q_atomic_state "carry")))) (:rules))""",
        gripper_planning_domain,
        repository,
    )
    (role,) = parsed_module.relation_features()
    module_data = policy.ModuleData()
    module_data.symbol = parsed_module.symbol().index()
    module_data.relation_features = [role.index()]
    module_data.entry_memory_state = parsed_module.entry_memory_state().index()
    module_data.memory_states = [state.index() for state in parsed_module.memory_states()]
    module = repository.insert(module_data)[0]
    assert module == parsed_module
    assert list(module.relation_features()) == [role]

    program_data = policy.ProgramData()
    program_data.entry_mod = module.index()
    program_data.modules = [module.index()]
    program = repository.insert(program_data)[0]
    assert program.entry_mod() == module
    assert list(program.modules()) == [module]
    assert policy.parse_program(str(program), gripper_planning_domain, repository) == program


def test_data_rich_comparison_is_bound() -> None:
    first = policy.MemoryStateData()
    first.name = "a"
    first_copy = policy.MemoryStateData()
    first_copy.name = "a"
    second = policy.MemoryStateData()
    second.name = "b"
    second_copy = policy.MemoryStateData()
    second_copy.name = "b"

    assert first == first_copy
    assert first != second
    assert first < second
    assert first <= first_copy
    assert second > first
    assert second >= second_copy
    with pytest.raises(TypeError):
        hash(first)


def test_task_class_rich_comparison_is_bound() -> None:
    first = GroundTaskClass()
    second = GroundTaskClass()

    assert first == second
    assert first <= second
    assert first >= second
    with pytest.raises(TypeError):
        hash(first)
