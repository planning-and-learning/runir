# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""What the tests need of pytyr: complete ground tasks, and the module of a search context's task kind."""

from types import ModuleType

from pytyr.planning import ground, lifted

from pyrunir.datasets import GroundTaskSearchContext, LiftedTaskSearchContext


def planning_module(search: GroundTaskSearchContext | LiftedTaskSearchContext) -> ModuleType:
    """Return pytyr.planning.ground for a ground search context, pytyr.planning.lifted for a lifted one."""
    return ground if isinstance(search, GroundTaskSearchContext) else lifted


def complete_ground_task(task: lifted.Task) -> ground.Task:
    """Return the ground task with every fact, also those that cannot influence the goal: features read them."""
    options = lifted.GroundTaskInstantiationOptions(disable_goal_relevance=True)
    return task.instantiate_ground_task(options).task
