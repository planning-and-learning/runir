# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

import gc

import pytest
from fixture_utils import record
from pytyr.formalism import PlanningDomain
from pyyggdrasil.serialization import Dictionaries

from pyrunir.datasets import GroundTaskSearchContext
from pyrunir.kr import DomainContext, GroundTaskContext, UndefinedSymbolError, features
from pyrunir.kr.classifier import parse_classifier
from pyrunir.kr.features import evaluate
from pyrunir.kr.measures.outputs import MeasureFeatureBoolean, MeasureFeatureNumerical
from pyrunir.kr.policy import Module, parse_module, parse_program
from pyrunir.kr.relational import expression, outputs

_MODULE_HEAD = "(:module (:symbol m) (:arguments) (:registers) (:entry s) (:memory s) "
_AT = '(q_input (ball room) (q_atomic_state "at"))'
_AT_ROBBY = '(q_input (room) (q_atomic_state "at-robby"))'
_BALL = '(q_input (ball) (q_atomic_state "ball"))'


def _module(expression_: str, category: str, domain: PlanningDomain, context: DomainContext) -> Module:
    return parse_module(
        _MODULE_HEAD + f"(:features (:{category} (:symbol value) (:expression {expression_}))) (:rules))",
        domain,
        context.policy_repository,
    )


def _relation_feature(expression_: str, domain: PlanningDomain, context: DomainContext) -> features.FeatureRelation:
    return _module(expression_, "relation", domain, context).relation_features()[0]


def _state_context(domain: DomainContext, search: GroundTaskSearchContext) -> features.GroundContext:
    task = GroundTaskContext(domain, search)
    state = search.state_repository.initial_state(search.axiom_evaluator)
    return features.GroundEvaluator(task).make_context(state)


def _printed(feature: features.FeatureRelation) -> str:
    """A relation feature's query as written: through the feature, which prints the features bound to its inputs."""
    return str(feature.variant())


def _num_rows(feature: features.FeatureRelation, context: features.GroundContext) -> int:
    return len(evaluate(feature, context).rows())


def _measured(feature: features.FeatureBoolean | features.FeatureNumerical) -> expression.Query:
    """The query a b_nonempty or n_count feature measures (its operand, an anonymous relational feature)."""
    measure = feature.variant()
    assert isinstance(measure, (MeasureFeatureBoolean, MeasureFeatureNumerical))
    relational = measure.operand().variant()
    assert isinstance(relational, outputs.RelationalFeatureRelation)
    return relational.query()


def _query(feature: features.FeatureRelation) -> expression.Query:
    """The query of a relation feature that is a relational feature."""
    relational = feature.variant()
    assert isinstance(relational, outputs.RelationalFeatureRelation)
    return relational.query()


@pytest.mark.parametrize(
    ("query", "expected"),
    [
        (_AT, 2),
        (f"(q_project (room) {_AT})", 1),
        (f"(q_project () {_AT})", 1),
        (f"(q_select_equal ball room {_AT})", 0),
        (f"(q_rename (room ball) {_AT})", 2),
        (f"(q_join {_AT} {_AT_ROBBY})", 2),
        (f"(q_union {_AT} {_AT})", 2),
        (f"(q_difference {_AT} {_AT})", 0),
    ],
)
def test_query_count_evaluation(
    gripper_planning_domain: PlanningDomain,
    ground_gripper_search_context: GroundTaskSearchContext,
    query: str,
    expected: int,
) -> None:
    domain = DomainContext(gripper_planning_domain)
    feature = _relation_feature(query, gripper_planning_domain, domain)
    assert _num_rows(feature, _state_context(domain, ground_gripper_search_context)) == expected
    assert _printed(feature) == query


def test_staticness_follows_inputs_to_their_bound_features(gripper_planning_domain: PlanningDomain) -> None:
    """A feature is static exactly when its expression is, an input as the feature bound to it (here a DL feature)."""
    domain = DomainContext(gripper_planning_domain)
    assert _relation_feature(_BALL, gripper_planning_domain, domain).is_static()
    assert not _relation_feature(_AT_ROBBY, gripper_planning_domain, domain).is_static()
    count = _module(f"(n_count {_BALL})", "numerical", gripper_planning_domain, domain).numerical_features()[0]
    assert count.is_static()


@pytest.mark.parametrize("family", ["policy", "classifier"])
def test_nested_query_owner_round_trip_bindings_complexity_and_serialization(
    gripper_planning_domain: PlanningDomain, family: str
) -> None:
    context = DomainContext(gripper_planning_domain)
    source = f"(b_nonempty (q_project (ball) {_AT}))"
    feature = f"(:boolean (:symbol value) (:expression {source}))"
    if family == "policy":
        head = "(:module (:symbol root) (:arguments) (:registers) (:entry m0) (:memory m0)"
        owner = parse_program(
            f"(:program (:entry root) {head} (:features {feature}) (:rules)))",
            gripper_planning_domain,
            context.policy_repository,
        )
        feature_view = owner.entry_mod().boolean_features()[0]
    else:
        owner = parse_classifier(
            f"(:classifier (:symbol root) (:features {feature}) (:expression (or (and value))))",
            gripper_planning_domain,
            context.classifier_repository,
        )
        feature_view = owner.features()[0]

    formatted = str(owner)
    assert source in formatted
    fresh_context = DomainContext(gripper_planning_domain)
    if family == "policy":
        reparsed = parse_program(formatted, gripper_planning_domain, fresh_context.policy_repository)
    else:
        reparsed = parse_classifier(formatted, gripper_planning_domain, fresh_context.classifier_repository)
    assert str(reparsed) == formatted

    assert str(feature_view.variant()) == source
    query = _measured(feature_view)
    project = query.variant()
    assert isinstance(project, expression.QueryProject)
    assert [column.name() for column in project.columns()] == ["ball"]
    atom = project.operand().variant()
    assert isinstance(atom, expression.QueryInputRelation)
    data = expression.QueryData()
    data.variant = atom.index()
    assert data.variant == atom.index()
    assert [column.name() for column in atom.columns()] == ["ball", "room"]
    assert list(expression.QueryProject.Fields.__members__) == ["operand", "columns", "plan"]
    assert list(expression.QueryColumn.Fields.__members__) == ["name"]

    dictionaries = Dictionaries()
    dictionaries.register_table(expression.Query, "queries", "q")
    # Its operand and columns: not the plan the repository derives from them (a table selects its fields).
    dictionaries.register_table(expression.QueryProject, "projects", "p", fields=("operand", "columns"))
    dictionaries.register_table(expression.QueryColumn, "columns", "c")
    dictionaries.register_table(
        expression.QueryInputRelation,
        "inputs",
        "i",
        project=lambda value: {"columns": [column.name() for column in value.columns()]},
    )
    assert dictionaries.serialize(query) == "q0"
    assert dictionaries.table(expression.QueryProject) == [{"columns": ["c0"], "operand": "q1"}]
    assert dictionaries.table(expression.QueryColumn) == [{"name": "ball"}]
    assert dictionaries.table(expression.QueryInputRelation) == [{"columns": ["ball", "room"]}]


_NAMED_QUERY_PROGRAM = """(:program (:entry root)
  (:module (:symbol root) (:arguments) (:registers)
    (:entry m0) (:memory m0 m1)
    (:features
      (:relation (:symbol candidates)
        (:expression (q_project (ball) (q_input (ball room) (q_atomic_state "at")))))
      (:relation (:symbol locations)
        (:expression (q_project (room ball) (q_input (ball room) (q_atomic_state "at"))))))
    (:rules
      (:rule (:symbol call) (:expression
        (:source-memory m0) (:target-memory m1)
        (:call (:conditions) (:callee worker) (:arguments candidates) (:effects))))))
  (:module (:symbol worker) (:arguments (:relation X 1)) (:registers (:relation R 2))
    (:entry m0) (:memory m0)
    (:features
      (:relation (:symbol matching)
        (:expression (q_project (ball) (q_join
          (q_input (ball) (:argument X))
          (q_input (ball room) (:register R))))))
      (:numerical (:symbol count)
        (:expression (n_count (q_input (ball room) (:register R))))))
    (:rules)))"""


def test_query_program_round_trip_preserves_named_references(gripper_planning_domain: PlanningDomain) -> None:
    context = DomainContext(gripper_planning_domain)
    program = parse_program(_NAMED_QUERY_PROGRAM, gripper_planning_domain, context.policy_repository)
    formatted = str(program)
    fresh_context = DomainContext(gripper_planning_domain)
    reparsed = parse_program(formatted, gripper_planning_domain, fresh_context.policy_repository)

    assert str(reparsed) == formatted
    assert reparsed.entry_mod().symbol().name() == "root"
    assert len(reparsed.entry_mod().memory_transitions()) == 1
    locations = next(feature for feature in reparsed.entry_mod().relation_features() if feature.symbol() == "locations")
    # A relation feature that is a projection of a query is the relational feature of the projection.
    assert _printed(locations) == f"(q_project (room ball) {_AT})"
    worker = next(module for module in reparsed.modules() if module.symbol().name() == "worker")
    assert [(argument.name(), argument.arity()) for argument in worker.relation_arguments()] == [("X", 1)]
    assert [(register.name(), register.arity()) for register in worker.registers()] == [("R", 2)]
    assert str(worker.relation_features()[0].variant()) == (
        "(q_project (ball) (q_join (q_input (ball) (:argument X)) (q_input (ball room) (:register R))))"
    )
    assert str(worker.numerical_features()[0].variant()) == "(n_count (q_input (ball room) (:register R)))"
    project = _query(worker.relation_features()[0]).variant()
    assert isinstance(project, expression.QueryProject)
    join = project.operand().variant()
    assert isinstance(join, expression.QueryJoin)
    assert [column.name() for column in join.columns()] == ["ball", "room"]
    assert list(expression.QueryJoin.Fields.__members__) == ["left_operand", "right_operand", "columns", "plan"]


@pytest.mark.parametrize(
    ("reference", "missing", "kind"),
    [
        ("argument X", "argument missing", "relation argument"),
        ("register R", "register missing", "register"),
    ],
)
def test_query_program_rejects_undefined_named_references(
    gripper_planning_domain: PlanningDomain, reference: str, missing: str, kind: str
) -> None:
    source = _NAMED_QUERY_PROGRAM.replace(reference, missing)
    context = DomainContext(gripper_planning_domain)
    with pytest.raises(UndefinedSymbolError, match=f"Undefined {kind}: missing") as raised:
        parse_program(source, gripper_planning_domain, context.policy_repository)
    assert raised.value.diagnostic.location is not None
    assert raised.value.diagnostic.location.begin == source.index("missing")


def test_query_column_retains_owner_after_list_and_repository_scope(gripper_planning_domain: PlanningDomain) -> None:
    def column_after_owner_scope() -> expression.QueryColumn:
        context = DomainContext(gripper_planning_domain)
        query = _query(_relation_feature(f"(q_rename (room ball) {_AT})", gripper_planning_domain, context))
        columns = query.variant().columns()
        assert isinstance(columns, list)
        assert all(isinstance(column, expression.QueryColumn) for column in columns)
        assert [column.name() for column in columns] == ["room", "ball"]
        column = columns[0]
        del columns, query, context
        return column

    column = column_after_owner_scope()
    gc.collect()
    assert column.name() == "room"


def test_native_query_construction_derives_schema_and_evaluates(
    gripper_planning_domain: PlanningDomain, ground_gripper_search_context: GroundTaskSearchContext
) -> None:
    domain = DomainContext(gripper_planning_domain)
    feature = _relation_feature(f"(q_join {_AT} {_AT_ROBBY})", gripper_planning_domain, domain)
    original = _query(feature).variant()
    assert isinstance(original, expression.QueryJoin)
    repository = domain.policy_repository.features_repository().expression_repository()
    by_index = record(
        expression.QueryJoinData,
        left_operand=original.right_operand().index(),
        right_operand=original.left_operand().index(),
    )
    by_view = record(
        expression.QueryJoinData, left_operand=original.right_operand(), right_operand=original.left_operand()
    )
    assert by_index == by_view
    joined = repository.insert(by_index)[0]
    assert [column.name() for column in joined.columns()] == ["room", "ball"]
    rewritten = repository.insert(record(expression.QueryData, variant=joined.index()))[0]

    # The rewritten query as a relational feature (of the expression repository),
    # and its feature (of the features repository).
    relational = repository.insert(record(outputs.RelationalFeatureRelationData, query=rewritten.index()))[0]
    wrapped = domain.policy_repository.features_repository().insert(
        record(features.FeatureRelationData, variant=relational.index(), symbol="")
    )[0]
    context = _state_context(domain, ground_gripper_search_context)
    assert _num_rows(wrapped, context) == _num_rows(feature, context) == 2


@pytest.mark.parametrize(
    "query",
    [
        f"(q_join (q_join {_AT} {_AT_ROBBY}) {_BALL})",
        f"(q_project (ball) (q_join {_AT} {_AT_ROBBY}))",
        f"(q_generic_join (ball room) (room ball) {_AT} {_BALL})",
        f"(q_union {_AT} (q_join {_AT} {_BALL}))",
    ],
)
def test_optimized_features_evaluate_like_originals(
    gripper_planning_domain: PlanningDomain, ground_gripper_search_context: GroundTaskSearchContext, query: str
) -> None:
    domain = DomainContext(gripper_planning_domain)
    context = _state_context(domain, ground_gripper_search_context)
    feature = _relation_feature(query, gripper_planning_domain, domain)
    statistics = outputs.collect_query_statistics(feature, [context])
    assert isinstance(statistics, outputs.QueryStatistics)
    assert statistics.objects is not None
    assert statistics.num_leaves() > 0

    for optimized in (
        outputs.optimize(feature, domain.policy_repository.features_repository()),
        outputs.optimize(feature, domain.policy_repository.features_repository(), statistics),
    ):
        assert optimized.symbol() == feature.symbol()
        assert _num_rows(optimized, context) == _num_rows(feature, context)
        # The optimized query prints as valid syntax that parses back to itself.
        printed = _printed(optimized)
        assert _query(_relation_feature(printed, gripper_planning_domain, domain)) == _query(optimized)


def test_generic_join_and_empty_bindings(gripper_planning_domain: PlanningDomain) -> None:
    domain = DomainContext(gripper_planning_domain)
    join = _relation_feature(f"(q_generic_join (ball room) (room ball) {_AT} {_BALL})", gripper_planning_domain, domain)
    join = _query(join).variant()
    assert isinstance(join, expression.QueryGenericJoin)
    assert [str(column) for column in join.variable_order()] == ["ball", "room"]
    assert [str(column) for column in join.output_order()] == ["room", "ball"]
    assert len(join.args()) == 2
    empty = _query(_relation_feature("(q_empty (ball))", gripper_planning_domain, domain)).variant()
    assert isinstance(empty, expression.QueryEmpty)
    assert [str(column) for column in empty.columns()] == ["ball"]
