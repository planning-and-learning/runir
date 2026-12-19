# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Regenerate execution outcome fields while preserving program inputs."""

import json
from pathlib import Path
from typing import NotRequired, TypedDict, cast

from pypddl.formalism import ParserOptions
from pypddl_datasets import data_root
from pytyr.formalism import Parser
from pytyr.planning.lifted import GroundTaskInstantiationOptions, Task
from pyyggdrasil.execution import ExecutionContext

from pyrunir.datasets import GroundTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, policy
from pyrunir.kr.policy import ProofStatus, parse_program

ROOT = Path(__file__).resolve().parents[5]
SUITE = ROOT / "tests/support/data/kr/policy/execution.json"


class Case(TypedDict):
    name: str
    program_file: str
    universal: bool
    status: NotRequired[str]
    num_vertices: NotRequired[int]
    num_edges: NotRequired[int]
    num_deadends: NotRequired[int]
    has_open_states: NotRequired[bool]


class Suite(TypedDict):
    cases: list[Case]


def main() -> None:
    suite = cast("Suite", json.loads(SUITE.read_text(encoding="utf-8")))
    benchmark = Path(data_root()) / "classical/profiling/blocksworld-large-simple"
    parser = Parser(benchmark / "domain.pddl", ParserOptions())
    planning_task = parser.parse_task(benchmark / "p-100-2.pddl", ParserOptions())
    planning_domain = parser.domain()
    execution_context = ExecutionContext(1)
    task = Task(planning_task).instantiate_ground_task(execution_context, GroundTaskInstantiationOptions()).task
    task_context = GroundTaskContext(DomainContext(planning_domain), GroundTaskSearchContext(task, execution_context))

    for case in suite["cases"]:
        if case["name"] == "load_deadend":  # not structurally terminating: the test expects find_solution to throw
            continue
        description = (ROOT / "tests/support/data" / case["program_file"]).read_text(encoding="utf-8")
        program = parse_program(description, planning_domain, task_context.domain_context.policy_repository)
        options = policy.GroundProgramSearchOptions()
        options.universal = case["universal"]
        result = policy.find_ground_solution(task_context, program, options)
        case["status"] = {
            ProofStatus.SUCCESS: "success",
            ProofStatus.FAILURE: "failure",
            ProofStatus.OUT_OF_TIME: "out_of_time",
            ProofStatus.OUT_OF_STATES: "out_of_states",
        }[result.status]
        case["num_vertices"] = result.graph.num_vertices
        case["num_edges"] = result.graph.num_edges
        case["num_deadends"] = len(result.deadend_states)
        case["has_open_states"] = bool(result.open_states)

    SUITE.write_text(json.dumps(suite, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
