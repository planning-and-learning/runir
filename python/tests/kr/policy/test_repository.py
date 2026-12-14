# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

from collections.abc import Callable
from typing import Protocol, TypeVar

import pytest
from fixture_utils import read_fixture, record
from pytyr.formalism import PlanningDomain

from pyrunir.datasets import GroundTaskClass
from pyrunir.kr import DomainContext
from pyrunir.kr.dl import ConstructorRepository as DlRepository
from pyrunir.kr import policy
from pyrunir.kr.uns import dl as uns_dl


def test_policy_repository_constructs_programmatically(gripper_planning_domain: PlanningDomain) -> None:
    policy_repository = policy.Repository(DlRepository(gripper_planning_domain))
    memory_state_data = policy.MemoryStateData()
    memory_state_data.name = "m0"
    memory_state = policy_repository.insert(memory_state_data)[0]
    assert memory_state.name() == "m0"
    assert policy_repository.insert(memory_state_data)[0] == memory_state


def test_classifier_features_construct_programmatically(gripper_planning_domain: PlanningDomain) -> None:
    repository = DomainContext(gripper_planning_domain).policy_repository
    classifier = uns_dl.parse_classifier(
        read_fixture("kr/uns/positive.classifier"), gripper_planning_domain, repository
    )
    feature = classifier.features()[0]
    concrete_data = policy.dl.ConcreteFeatureBooleanData()
    concrete_data.feature = feature.variant().feature().index()
    concrete_data.symbol = feature.variant().symbol()
    concrete = repository.insert(concrete_data)[0]
    assert concrete == feature.variant()
    data = policy.dl.FeatureBooleanData()
    data.variant = concrete.index()
    assert repository.insert(data)[0] == feature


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



def _check_policy(domain: PlanningDomain) -> None:
    repository = DomainContext(domain).policy_repository
    module = policy.dl.parse_module(f"{_MODULE})", domain, repository)
    (boolean,) = module.boolean_features()
    (numerical,) = module.numerical_features()
    assert boolean.variant().feature() == boolean.variant().feature()
    assert boolean.variant().feature() == boolean.variant().feature()
    concrete_boolean = repository.insert(
        record(
            policy.dl.ConcreteFeatureBooleanData,
            feature=boolean.variant().feature().index(),
            symbol=boolean.variant().symbol(),
        )
    )[0]
    assert concrete_boolean == boolean.variant()
    assert repository.insert(record(policy.dl.FeatureBooleanData, variant=concrete_boolean.index()))[0] == boolean
    assert numerical.variant().feature() == numerical.variant().feature()
    assert numerical.variant().feature() == numerical.variant().feature()
    concrete_numerical = repository.insert(
        record(
            policy.dl.ConcreteFeatureNumericalData,
            feature=numerical.variant().feature().index(),
            symbol=numerical.variant().symbol(),
        )
    )[0]
    assert concrete_numerical == numerical.variant()
    assert repository.insert(record(policy.dl.FeatureNumericalData, variant=concrete_numerical.index()))[0] == numerical

    b, n = boolean.index(), numerical.index()
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteConditionBooleanPositiveData, feature=b)), boolean
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteConditionBooleanNegativeData, feature=b)), boolean
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteConditionNumericalEqualZeroData, feature=n)), numerical
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteConditionNumericalGreaterZeroData, feature=n)), numerical
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteEffectBooleanPositiveData, feature=b)), boolean
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteEffectBooleanNegativeData, feature=b)), boolean
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteEffectBooleanUnchangedData, feature=b)), boolean
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteEffectNumericalIncreasesData, feature=n)), numerical
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteEffectNumericalDecreasesData, feature=n)), numerical
    )
    _check_observation(
        lambda: repository.insert(record(policy.dl.ConcreteEffectNumericalUnchangedData, feature=n)), numerical
    )


def test_features_and_observations_have_consistent_accessors(gripper_planning_domain: PlanningDomain) -> None:
    _check_policy(gripper_planning_domain)


def test_policy_module_role_features_and_program_modules_construct_programmatically(
    gripper_planning_domain: PlanningDomain,
) -> None:
    repository = DomainContext(gripper_planning_domain).policy_repository
    parsed_module = policy.dl.parse_module(
        """(:module (:symbol main) (:arguments) (:registers) (:entry m0) (:memory m0)
          (:features (:role (:symbol carrying) (:expression (r_atomic_state "carry")))) (:rules))""",
        gripper_planning_domain,
        repository,
    )
    (role,) = parsed_module.role_features()
    module_data = policy.ModuleData()
    module_data.symbol = parsed_module.symbol().index()
    module_data.role_features = [role.index()]
    module_data.entry_memory_state = parsed_module.entry_memory_state().index()
    module_data.memory_states = [state.index() for state in parsed_module.memory_states()]
    module = repository.insert(module_data)[0]
    assert module == parsed_module
    assert list(module.role_features()) == [role]

    program_data = policy.ProgramData()
    program_data.entry_mod = module.index()
    program_data.modules = [module.index()]
    program = repository.insert(program_data)[0]
    assert program.entry_mod() == module
    assert list(program.modules()) == [module]
    assert policy.dl.parse_program(str(program), gripper_planning_domain, repository) == program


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
