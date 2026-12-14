# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

from typing import Literal, TypedDict, cast

import pytest
from fixture_utils import load_fixture, read_fixture
from pytyr.formalism import PlanningDomain

from pyrunir.kr import SemanticError
from pyrunir.kr.dl import ConstructorRepository as DlRepository
from pyrunir.kr import policy
from pyrunir.kr.policy import dl


class ParserFixture(TypedDict):
    name: str
    parser: Literal["module", "program"]
    file: str
    error: str


_SUITE = load_fixture("kr/policy/parser_negative.json")
CASES = cast("list[ParserFixture]", _SUITE["cases"])


def _parse(case: ParserFixture, description: str, domain: PlanningDomain) -> None:
    """Parse ``description`` with the parser that ``case`` names."""
    repository = policy.Repository(DlRepository(domain))
    if case["parser"] == "module":
        dl.parse_module(description, domain, repository)
    else:
        dl.parse_program(description, domain, repository)


@pytest.mark.parametrize("case", CASES, ids=[case["name"] for case in CASES])
def test_parser_negative_fixture(case: ParserFixture, gripper_planning_domain: PlanningDomain) -> None:
    description = read_fixture(case["file"])

    with pytest.raises(SemanticError, match=case["error"]):
        _parse(case, description, gripper_planning_domain)
