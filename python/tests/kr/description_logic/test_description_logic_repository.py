# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import gc
import sys
from collections.abc import Callable
from typing import TypeVar

import pytest
from fixture_utils import record
from pytyr.formalism import PlanningDomain

from pyrunir.kr import description_logic, features

T = TypeVar("T")


def _created(insert: Callable[[], tuple[T, bool]]) -> T:
    """Insert once, check that reinserting the same data returns the same view, and return it."""
    result = insert()[0]
    assert insert()[0] == result
    return result


def test_insert_returns_creation_flag_and_retains_owner_on_view(gripper_planning_domain: PlanningDomain) -> None:
    def create_view() -> description_logic.semantics.ConceptSemanticTop:
        features_repository = features.Repository(gripper_planning_domain)
        repository = features_repository.description_logic_repository()
        data = description_logic.semantics.ConceptSemanticTopData()
        before = sys.getrefcount(repository)
        result = repository.insert(data)
        assert isinstance(result, tuple)
        view, inserted = result
        assert inserted is True
        assert repository.insert(data) == (view, False)
        del result
        assert sys.getrefcount(repository) > before
        return view

    view = create_view()
    gc.collect()
    assert str(view) == "(c_top)"


@pytest.mark.parametrize("category", ["Concept", "Role"])
def test_repository_constructs_inputs(gripper_planning_domain: PlanningDomain, category: str) -> None:
    features_repository = features.Repository(gripper_planning_domain)
    repository = features_repository.description_logic_repository()
    assert description_logic.Repository is description_logic.semantics.Repository
    # An input names the relation feature bound to it by index.
    data_types = {
        "Concept": description_logic.DescriptionLogicInputConceptData,
        "Role": description_logic.DescriptionLogicInputRoleData,
    }
    data = record(data_types[category], feature=features.InputSlotRelationIndex(3))
    reference = _created(lambda: repository.insert(data))
    assert reference.feature() == features.InputSlotRelationIndex(3)
