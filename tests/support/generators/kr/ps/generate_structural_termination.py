# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Regenerate the one-memory modules' structural-termination status fields."""

import json
from pathlib import Path
from typing import TypedDict, cast

from pypddl.formalism import ParserOptions
from pypddl_datasets import data_root
from pytyr.formalism import Parser

from pyrunir.kr.description_logic import Repository as DescriptionLogicRepository
from pyrunir.kr.policy import Repository
from pyrunir.kr.policy.dl import parse_module, structural_termination

ROOT = Path(__file__).resolve().parents[5]
SUITE = ROOT / "tests/support/data/kr/policy/structural_termination.json"


class Case(TypedDict):
    name: str
    file: str
    terminating: bool


class Suite(TypedDict):
    modules: list[Case]


def main() -> None:
    suite = cast("Suite", json.loads(SUITE.read_text(encoding="utf-8")))
    planning_domain = Parser(Path(data_root()) / "classical/tests/gripper/domain.pddl", ParserOptions()).domain()

    repository = Repository(DescriptionLogicRepository(planning_domain))
    for case in suite["modules"]:
        description = (ROOT / "tests/support/data" / case["file"]).read_text(encoding="utf-8")
        case["terminating"] = structural_termination(
            parse_module(description, planning_domain, repository)
        ).is_terminating()

    SUITE.write_text(json.dumps(suite, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
