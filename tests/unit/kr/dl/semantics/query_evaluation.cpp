// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "planning_fixtures.hpp"
#include "record_copy.hpp"
#include "runir/kr/dl/syntax/datas.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "state_builders.hpp"

#include <algorithm>
#include <array>
#include <cista/serialization.h>
#include <filesystem>
#include <gtest/gtest.h>
#include <limits>
#include <optional>
#include <runir/kr/relational/semantics/operations.hpp>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/semantics/object_rows.hpp>
#include <runir/kr/dl/syntax/query_data.hpp>
#include <runir/kr/dl/syntax/query_view.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/builder.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include "runir/kr/dl/semantics/evaluation_detail.hpp"
#include <runir/kr/dl/semantics/evaluation.hpp>
#include <runir/kr/dl/semantics/evaluation_storage.hpp>
#include <runir/kr/dl/semantics/state_evaluation_context.hpp>
#include <runir/kr/features/dl/syntax/parser.hpp>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <tyr/formalism/interning.hpp>
#include <tyr/formalism/planning/parser.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/elements/copy.hpp>
#include <urd/elements/hash.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/execution/onetbb.hpp>
#include <yggdrasil/formalism/copy.hpp>

namespace runir::tests
{
namespace
{

// What a query or numerical record keeps besides its fields, derived when it is inserted.
template<typename D>
concept SchemaRecord = requires(const D& data) { data.schema; };
template<typename D>
concept PlannedRecord = requires(const D& data) { data.plan; };
template<typename D>
concept KeyedPlanRecord = requires(const D& data) { data.plan.left_keys; };
template<typename D>
concept TwoSidedPlanRecord = requires(const D& data) { data.plan.left_position; };
template<typename D>
concept OneSidedPlanRecord = requires(const D& data) { data.plan.position; };
/// A distance: the numerical with an edges operand, which keeps a plan.
template<typename V>
concept DistanceView = requires(const V& view) { view.edges(); };
using ObjectIndex = urd::index<tyr::formalism::Object>;
using ColumnIndex = urd::index<ygg::Column>;

/// The raw object indices of a relation row.
urd::Store<urd::sequence<ObjectIndex>> object_values(const auto& row)
{
    auto result = urd::Store<urd::sequence<ObjectIndex>> {};
    for (size_t i = 0; i < row.values().size(); ++i)
        result.push_back(ObjectIndex(ygg::decode_value<ygg::uint_t>(row.value(i))));
    return result;
}

/// The column labels of a schema.
urd::Store<urd::sequence<ColumnIndex>> column_labels(std::span<const ygg::ColumnLayout> columns)
{
    auto result = urd::Store<urd::sequence<ColumnIndex>> {};
    for (const auto& column : columns)
        result.push_back(column.label);
    return result;
}

static_assert(!std::same_as<ColumnIndex, urd::index<tyr::formalism::Object>>);
static_assert(!std::is_convertible_v<urd::index<tyr::formalism::Object>, ColumnIndex>);

template<tyr::TaskKind Kind>
auto query_search_context()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/dl/query";
    if constexpr (std::same_as<Kind, tyr::GroundTag>)
        return make_ground_context(directory / "domain.pddl", directory / "task.pddl");
    else
        return make_lifted_context(directory / "domain.pddl", directory / "task.pddl");
}

auto parse_query(const std::string& expression, tyr::formalism::DomainView domain, kr::dl::ConstructorRepository& repository)
{
    const auto count = kr::features::dl::parse_numerical("(n_count " + expression + ")", domain, repository);
    return std::get<urd::index_view<kr::dl::Query<>, runir::kr::dl::ConstructorRepository>>(
        std::get<urd::index_view<kr::dl::Numerical<kr::dl::SemanticFamily, kr::dl::CountTag>, runir::kr::dl::ConstructorRepository>>(count.variant())
            .operand());
}

template<typename Data, typename Check>
void check_relocated_data(const Data& data, Check check)
{
    auto relocated = [&]
    {
        const auto original = cista::serialize(data);
        auto copy = original;
        EXPECT_NE(copy.data(), original.data());
        return copy;
    }();
    const auto* decoded = cista::deserialize<Data>(relocated);
    EXPECT_EQ(*decoded, data);
    EXPECT_EQ(decoded->index, data.index);
    check(*decoded);
}

template<typename Context>
auto persistent_context(Context& source,
                        kr::dl::semantics::DenotationCaches& caches,
                        kr::dl::semantics::DenotationRepository& repository,
                        kr::dl::semantics::EvaluationStorage& intermediates)
{
    return kr::dl::semantics::StateEvaluationContext<typename Context::KindType, std::remove_cvref_t<decltype(source.state())>>(source.state(),
                                                                                                                                source.builder(),
                                                                                                                                caches,
                                                                                                                                repository,
                                                                                                                                intermediates,
                                                                                                                                source.arguments(),
                                                                                                                                source.registers());
}

void check_cached_queries()
{
    const auto search = query_search_context<tyr::GroundTag>();
    const auto state = search->state_repository->share(search->state_repository->initial_state(*search->axiom_evaluator));
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(search->task->repository());
    auto other_repository = std::make_shared<kr::dl::ConstructorRepository>(search->task->repository());
    auto& repo = *repository;
    auto builder = kr::dl::semantics::Builder();
    auto denotations = kr::dl::semantics::DenotationRepository(search->task->repository());
    auto storage = kr::dl::semantics::EvaluationStorage(denotations);
    auto& caches = storage.caches();
    auto context = kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>(state, builder, storage);

    auto column_data = urd::data<kr::dl::QueryColumn>();
    column_data.name = "x";
    const auto x = repo.insert(column_data).first.index();
    column_data.name = "renamed";
    const auto renamed_column = repo.insert(column_data).first.index();
    auto top_data = urd::data<kr::dl::Concept<kr::dl::SemanticFamily, kr::dl::TopTag>>();
    auto top_wrapper = urd::data<kr::dl::Constructor<kr::dl::ConceptTag>>(repo.insert(top_data).first.index(), false);
    const auto top = repo.insert(top_wrapper).first;
    using Lift = kr::dl::Query<kr::dl::QueryConceptTag>;
    auto lift_data = urd::data<Lift>();
    lift_data.operand = top.index();
    EXPECT_THROW(static_cast<void>(repo.insert(lift_data)), std::invalid_argument);
    EXPECT_EQ(repo.template size<Lift>(), 0);
    lift_data.columns.push_back(x);
    const auto [lift, created] = repo.insert(lift_data);
    EXPECT_TRUE(created);
    const auto [duplicate_lift, duplicate_created] = repo.insert(lift_data);
    EXPECT_FALSE(duplicate_created);
    EXPECT_EQ(duplicate_lift.index(), lift.index());
    EXPECT_EQ(repo.template size<Lift>(), 1);
    auto query_data = urd::data<kr::dl::Query<>>();
    query_data.variant = lift.index();
    const auto query = repo.insert(query_data).first;
    auto rename_data = urd::data<kr::dl::Query<kr::dl::QueryRenameTag>>();
    rename_data.operand = query.index();
    rename_data.columns.push_back(renamed_column);
    query_data.variant = repo.insert(rename_data).first.index();
    const auto renamed = repo.insert(query_data).first;

    auto expected_columns = urd::Store<urd::sequence<urd::index<kr::dl::QueryColumn>>, urd::flat>();
    expected_columns.push_back(renamed_column);
    expected_columns.push_back(x);
    const auto check_inferred_schema = [&](auto& data)
    {
        const auto concrete = repo.insert(data).first;
        EXPECT_EQ(repo[concrete.index()]->columns, expected_columns);

        check_relocated_data(*repo[concrete.index()],
                             [&](const auto& decoded)
                             {
                                 EXPECT_EQ(decoded.columns, expected_columns);
                                 if constexpr (SchemaRecord<std::remove_cvref_t<decltype(decoded)>>)
                                 {
                                     EXPECT_TRUE(std::ranges::equal(decoded.schema, concrete.schema()));
                                 }
                                 if constexpr (PlannedRecord<std::remove_cvref_t<decltype(data)>>)
                                 {
                                     EXPECT_TRUE(std::ranges::equal(decoded.plan.output_columns, concrete.schema()));
                                 }
                                 if constexpr (KeyedPlanRecord<std::remove_cvref_t<decltype(data)>>)
                                 {
                                     EXPECT_TRUE(std::ranges::equal(decoded.plan.left_keys, data.plan.left_keys));
                                     EXPECT_TRUE(std::ranges::equal(decoded.plan.right_keys, data.plan.right_keys));
                                     EXPECT_TRUE(std::ranges::equal(decoded.plan.right_payload, data.plan.right_payload));
                                 }
                                 if constexpr (TwoSidedPlanRecord<std::remove_cvref_t<decltype(decoded)>>)
                                 {
                                     EXPECT_EQ(decoded.plan.left_position, 1);
                                     EXPECT_EQ(decoded.plan.right_position, 0);
                                 }
                                 if constexpr (OneSidedPlanRecord<std::remove_cvref_t<decltype(decoded)>>)
                                 {
                                     EXPECT_EQ(decoded.plan.position, 1);
                                 }
                             });

        // Derived columns, plans and positions neither change identity nor override child schemas.
        auto stale = runir::tests::copy_fields(data);
        stale.columns.clear();
        stale.columns.push_back(x);
        stale.columns.push_back(x);
        if constexpr (SchemaRecord<std::remove_cvref_t<decltype(stale)>>)
            stale.schema.clear();
        if constexpr (PlannedRecord<std::remove_cvref_t<decltype(stale)>>)
            stale.plan = {};
        EXPECT_EQ(stale, *repo[concrete.index()]);
        const auto [same, stale_created] = repo.insert(stale);
        EXPECT_FALSE(stale_created);
        EXPECT_EQ(same.index(), concrete.index());
        EXPECT_EQ(stale.columns, expected_columns);
        if constexpr (SchemaRecord<std::remove_cvref_t<decltype(stale)>>)
        {
            EXPECT_TRUE(std::ranges::equal(stale.schema, concrete.schema()));
        }
        if constexpr (PlannedRecord<std::remove_cvref_t<decltype(stale)>>)
        {
            EXPECT_TRUE(std::ranges::equal(stale.plan.output_columns, concrete.schema()));
        }
        if constexpr (TwoSidedPlanRecord<std::remove_cvref_t<decltype(stale)>>)
        {
            EXPECT_EQ(stale.plan.left_position, 1);
            EXPECT_EQ(stale.plan.right_position, 0);
        }
        if constexpr (OneSidedPlanRecord<std::remove_cvref_t<decltype(stale)>>)
        {
            EXPECT_EQ(stale.plan.position, 1);
        }
        urd::clear_fields(stale);
        if constexpr (SchemaRecord<std::remove_cvref_t<decltype(stale)>>)
        {
            EXPECT_TRUE(stale.schema.empty());
        }
        if constexpr (PlannedRecord<std::remove_cvref_t<decltype(stale)>>)
        {
            EXPECT_TRUE(stale.plan.output_columns.empty());
        }
        if constexpr (TwoSidedPlanRecord<std::remove_cvref_t<decltype(stale)>>)
        {
            EXPECT_EQ(stale.plan.left_position, 0);
            EXPECT_EQ(stale.plan.right_position, 0);
        }
        if constexpr (OneSidedPlanRecord<std::remove_cvref_t<decltype(stale)>>)
        {
            EXPECT_EQ(stale.plan.position, 0);
        }

        query_data.variant = concrete.index();
        const auto wrapper = repo.insert(query_data).first;
        EXPECT_TRUE(std::ranges::equal(columns_of(wrapper), expected_columns, {}, [](auto column) { return column.index(); }));
        return wrapper;
    };
    auto join_data = urd::data<kr::dl::Query<kr::dl::QueryJoinTag>>();
    join_data.left_operand = renamed.index();
    join_data.right_operand = query.index();
    const auto joined = check_inferred_schema(join_data);
    join_data.left_operand = joined.index();
    check_inferred_schema(join_data);  // The shared x column is not appended twice.
    check_relocated_data(join_data,
                         [&](const auto& decoded)
                         {
                             auto relations = ygg::FreeScratchRelations();
                             auto left_operand = relations.draw(decoded.plan.left_columns);
                             auto right_operand = relations.draw(decoded.plan.right_columns);
                             auto result = relations.draw(decoded.plan.output_columns);
                             left_operand->insert(std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(10)),
                                                                              ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(20)) });
                             left_operand->insert(std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(30)),
                                                                              ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(40)) });
                             right_operand->insert(std::array<ygg::Value, 1> { ygg::encode_value<ygg::uint_t>(static_cast<ygg::uint_t>(20)) });
                             runir::kr::relational::Workspace scratch;
                             runir::kr::relational::join(left_operand->view(), right_operand->view(), decoded.plan, *result, scratch);
                             EXPECT_EQ(result->view().rows().size(), 1);
                             EXPECT_TRUE(result->view().contains(std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(ygg::uint_t(10)),
                                                                                             ygg::encode_value<ygg::uint_t>(ygg::uint_t(20)) }));
                         });
    const auto slice_position = [](const runir::kr::relational::ColumnSlice& slice) { return slice.value; };
    const auto check_projection_plan = [&](auto& data, auto positions)
    {
        const auto concrete = repo.insert(data).first;
        check_relocated_data(*repo[concrete.index()],
                             [&](const auto& decoded)
                             {
                                 EXPECT_TRUE(std::ranges::equal(decoded.plan.positions, positions, {}, slice_position));
                                 auto relations = ygg::FreeScratchRelations();
                                 auto input = relations.draw(decoded.plan.input_columns);
                                 auto result = relations.draw(decoded.plan.output_columns);
                                 urd::Store<urd::sequence<ObjectIndex>> row;
                                 row.reserve(decoded.plan.input_columns.size());
                                 for (size_t i = 0; i < decoded.plan.input_columns.size(); ++i)
                                     row.emplace_back(10 + i);
                                 urd::Store<urd::sequence<ygg::Value>> bytes;
                                 input->insert(kr::dl::encode_object_row(row, bytes));
                                 runir::kr::relational::Workspace scratch;
                                 runir::kr::relational::project(input->view(), decoded.plan, *result, scratch);
                                 ASSERT_EQ(result->view().rows().size(), 1);
                                 for (size_t i = 0; i < positions.size(); ++i)
                                     EXPECT_EQ(ObjectIndex(ygg::decode_value<ygg::uint_t>(ygg::value_of(result->view().row(0), i))),
                                               ObjectIndex(10 + positions[i]));
                             });
        auto stale = runir::tests::copy_fields(data);
        stale.plan = {};
        EXPECT_EQ(stale, *repo[concrete.index()]);
        const auto [same, stale_created] = repo.insert(stale);
        EXPECT_FALSE(stale_created);
        EXPECT_EQ(same.index(), concrete.index());
        EXPECT_TRUE(std::ranges::equal(stale.plan.positions, positions, {}, slice_position));
        urd::clear_fields(stale);
        EXPECT_TRUE(stale.plan.input_columns.empty());
        EXPECT_TRUE(stale.plan.output_columns.empty());
        EXPECT_TRUE(stale.plan.positions.empty());
    };
    auto project_data = urd::data<kr::dl::Query<kr::dl::QueryProjectTag>>();
    project_data.operand = joined.index();
    project_data.columns.push_back(x);
    project_data.columns.push_back(renamed_column);
    check_projection_plan(project_data, std::array<size_t, 2> { 1, 0 });
    auto role_projection_data = urd::data<kr::dl::QueryProjection<kr::dl::RoleTag>>();
    role_projection_data.operand = project_data.operand;
    role_projection_data.columns = project_data.columns;
    check_projection_plan(role_projection_data, std::array<size_t, 2> { 1, 0 });

    auto union_data = urd::data<kr::dl::Query<kr::dl::QueryUnionTag>>();
    union_data.left_operand = joined.index();
    union_data.right_operand = joined.index();
    check_inferred_schema(union_data);
    auto difference_data = urd::data<kr::dl::Query<kr::dl::QueryDifferenceTag>>();
    difference_data.left_operand = joined.index();
    difference_data.right_operand = joined.index();
    check_inferred_schema(difference_data);
    auto equal_data = urd::data<kr::dl::Query<kr::dl::QuerySelectEqualTag>>();
    equal_data.operand = joined.index();
    equal_data.left_column = x;
    equal_data.right_column = renamed_column;
    check_inferred_schema(equal_data);
    auto value_data = urd::data<kr::dl::Query<kr::dl::QuerySelectValueTag>>();
    value_data.operand = joined.index();
    value_data.column = x;
    value_data.object = search->task->domain().domain().constants()[0].index();
    check_inferred_schema(value_data);

    auto count_data = urd::data<kr::dl::Numerical<kr::dl::SemanticFamily, kr::dl::CountTag>>(renamed.index());
    auto count_wrapper = urd::data<kr::dl::Constructor<kr::dl::NumericalTag>>(repo.insert(count_data).first.index(), false);
    const auto count = repo.insert(count_wrapper).first;
    EXPECT_EQ(kr::dl::semantics::evaluate<tyr::GroundTag>(count, context).value(), 3);
    EXPECT_EQ(kr::dl::semantics::evaluate<tyr::GroundTag>(count, context).value(), 3);
    EXPECT_TRUE(caches.find(true, top).has_value());

    auto projection_data = urd::data<kr::dl::QueryProjection<kr::dl::ConceptTag>>();
    projection_data.operand = renamed.index();
    projection_data.columns.push_back(renamed_column);
    check_projection_plan(projection_data, std::array<size_t, 1> { 0 });
    auto projection_wrapper = urd::data<kr::dl::Constructor<kr::dl::ConceptTag>>(repo.insert(projection_data).first.index(), false);
    const auto projection = repo.insert(projection_wrapper).first;
    EXPECT_EQ(kr::dl::semantics::evaluate<tyr::GroundTag>(projection, context).value().count(), 3);

    const auto held = kr::dl::semantics::evaluate<tyr::GroundTag>(renamed, context);
    const auto held_storage = std::vector(held.rows().begin(), held.rows().end());
    const auto* held_columns = held.columns().data();
    EXPECT_EQ(held.columns()[0].label, ColumnIndex(ygg::uint_t(renamed_column.value)));
    EXPECT_NE(held_columns, schema_of(renamed).data());
    EXPECT_TRUE(std::ranges::equal(held.columns(), schema_of(renamed)));
    EXPECT_TRUE(std::ranges::equal(kr::dl::semantics::evaluate<tyr::GroundTag>(query, context).rows(), held_storage));
    auto nested_rename_data = runir::tests::copy_fields(rename_data);
    nested_rename_data.operand = renamed.index();
    nested_rename_data.columns[0] = x;
    query_data.variant = repo.insert(nested_rename_data).first.index();
    const auto nested = kr::dl::semantics::evaluate<tyr::GroundTag>(repo.insert(query_data).first, context);
    EXPECT_EQ(nested.columns()[0].label, ColumnIndex(ygg::uint_t(x.value)));
    EXPECT_TRUE(std::ranges::equal(nested.rows(), held_storage));
    EXPECT_EQ(nested.rows().size(), held.rows().size());
    EXPECT_EQ(held.columns()[0].label, ColumnIndex(ygg::uint_t(renamed_column.value)));
    // Owned labels and shared rows remain valid during repository/cache growth.
    for (int i = 0; i < 64; ++i)
    {
        column_data.name = "extra_" + std::to_string(i);
        const auto extra_column = repo.insert(column_data).first.index();
        rename_data.columns[0] = extra_column;
        query_data.variant = repo.insert(rename_data).first.index();
        const auto extra_query = repo.insert(query_data).first;
        const auto other = kr::dl::semantics::evaluate<tyr::GroundTag>(extra_query, context);
        EXPECT_TRUE(std::ranges::equal(other.rows(), held_storage));
        EXPECT_EQ(held.rows().size(), 3);
        EXPECT_EQ(held.columns().data(), held_columns);
        EXPECT_EQ(held.columns()[0].label, ColumnIndex(ygg::uint_t(renamed_column.value)));
        EXPECT_EQ(other.columns()[0].label, ColumnIndex(ygg::uint_t(extra_column.value)));
    }

    // Repositories from one factory have distinct identities even when query indices match.
    auto& other_repo = *other_repository;
    EXPECT_NE(other_repo.layer(), repo.layer());
    column_data.name = "unused";
    static_cast<void>(other_repo.insert(column_data));
    column_data.name = "other";
    const auto other_column = other_repo.insert(column_data).first.index();
    top_wrapper.variant = other_repo.insert(top_data).first.index();
    lift_data.operand = other_repo.insert(top_wrapper).first.index();
    lift_data.columns[0] = other_column;
    query_data.variant = other_repo.insert(lift_data).first.index();
    const auto other_query = other_repo.insert(query_data).first;
    ASSERT_EQ(other_query.index(), query.index());
    ASSERT_NE(other_column, x);
    const auto cached = kr::dl::semantics::evaluate<tyr::GroundTag>(query, context);
    const auto other_cached = kr::dl::semantics::evaluate<tyr::GroundTag>(other_query, context);
    EXPECT_EQ(cached.columns()[0].label, ColumnIndex(ygg::uint_t(x.value)));
    EXPECT_EQ(other_cached.columns()[0].label, ColumnIndex(ygg::uint_t(other_column.value)));
    EXPECT_EQ(cached.rows().size(), 3);
    EXPECT_EQ(other_cached.rows().size(), 3);
    EXPECT_NE(cached, other_cached);
    EXPECT_TRUE(std::ranges::equal(cached.rows(), other_cached.rows()));
    EXPECT_TRUE(std::ranges::equal(kr::dl::semantics::evaluate<tyr::GroundTag>(query, context).rows(), cached.rows()));
    EXPECT_TRUE(std::ranges::equal(kr::dl::semantics::evaluate<tyr::GroundTag>(other_query, context).rows(), other_cached.rows()));

    // Clear invalidates the borrowed views; reevaluation reconstructs rows and schemas.
    storage.reset_all();
    EXPECT_TRUE(caches.queries(true).empty());
    EXPECT_TRUE(caches.queries(false).empty());
    const auto rebuilt = kr::dl::semantics::evaluate<tyr::GroundTag>(renamed, context);
    EXPECT_EQ(rebuilt.rows().size(), 3);
    EXPECT_EQ(rebuilt.columns()[0].label, ColumnIndex(ygg::uint_t(renamed_column.value)));
    EXPECT_TRUE(std::ranges::equal(rebuilt.rows(), kr::dl::semantics::evaluate<tyr::GroundTag>(query, context).rows()));
    storage.reset_all();
    repo.clear();
}

template<tyr::TaskKind Kind>
void check_query_cache_across_bindings()
{
    const auto search = query_search_context<Kind>();
    const auto state = search->state_repository->share(search->state_repository->initial_state(*search->axiom_evaluator));
    const auto domain = search->task->domain().domain();
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(search->task->repository());
    auto builder = kr::dl::semantics::Builder();
    auto denotations = kr::dl::semantics::DenotationRepository(search->task->repository());
    auto storage = kr::dl::semantics::EvaluationStorage(denotations);
    auto& caches = storage.caches();
    auto empty_arguments = urd::data<kr::dl::semantics::CallArguments>();
    auto registers = urd::data<kr::dl::semantics::RegisterValues>();
    registers.concept_values.resize(1);
    registers.role_values.resize(1);
    auto context = kr::dl::semantics::StateEvaluationContext<Kind>(state,
                                                                   builder,
                                                                   storage,
                                                                   denotations.insert(empty_arguments).first,
                                                                   denotations.insert(registers).first);
    const auto a = domain.constants()[0];
    const auto b = domain.constants()[1];
    const auto c = domain.constants()[2];
    auto persistent_memo = kr::dl::semantics::DenotationCaches {};
    auto persistent = persistent_context(context, persistent_memo, denotations, storage);
    const auto a_set = kr::dl::semantics::evaluate<Kind>(kr::features::dl::parse_concept(R"((c_nominal "a"))", domain, *repository), persistent);
    const auto b_set = kr::dl::semantics::evaluate<Kind>(kr::features::dl::parse_concept(R"((c_nominal "b"))", domain, *repository), persistent);
    auto argument_values = urd::data<kr::dl::semantics::CallArguments>();
    argument_values.concept_arguments.push_back(a_set.index());
    const auto make_bound = [&]
    {
        return kr::dl::semantics::StateEvaluationContext<Kind>(state,
                                                               builder,
                                                               storage,
                                                               denotations.insert(argument_values).first,
                                                               denotations.insert(registers).first);
    };
    registers.concept_values[0] = a.index();
    registers.role_values[0] = ::cista::pair(a.index(), b.index());
    auto bound = make_bound();
    const auto fixed = parse_query(R"((q_atomic_state "fixed" (x y z)))", domain, *repository);
    const auto register_count =
        kr::features::dl::parse_numerical(R"((n_count (q_join (q_atomic_state "fixed" (x y z)) (q_concept x (c_register 0)))))", domain, *repository);
    const auto argument = parse_query(R"((q_join (q_atomic_state "fixed" (x y z)) (q_concept x (c_argument 0))))", domain, *repository);
    const auto role_register = parse_query(R"((q_join (q_atomic_state "fixed" (x y z)) (q_role (x y) (r_register 0))))", domain, *repository);
    const auto register_rhs = parse_query(R"((q_join (q_concept z (c_register 0)) (q_atomic_state "fixed" (x y z))))", domain, *repository);
    const auto role_register_rhs = parse_query(R"((q_join (q_role (x y) (r_register 0)) (q_atomic_state "fixed" (y x z))))", domain, *repository);

    const auto fixed_rows = kr::dl::semantics::evaluate<Kind>(fixed, bound);
    EXPECT_EQ(kr::dl::semantics::evaluate<Kind>(register_count, bound).value(), 1);
    EXPECT_EQ(kr::dl::semantics::evaluate<Kind>(argument, bound).rows().size(), 1);
    EXPECT_EQ(kr::dl::semantics::evaluate<Kind>(role_register, bound).rows().size(), 1);
    const auto rhs_rows = kr::dl::semantics::evaluate<Kind>(register_rhs, bound);
    EXPECT_EQ(rhs_rows.rows().size(), 1);
    EXPECT_TRUE(rhs_rows.contains(std::array<ygg::Value, 3> { ygg::encode_value<ygg::uint_t>(a.index().value),
                                                              ygg::encode_value<ygg::uint_t>(c.index().value),
                                                              ygg::encode_value<ygg::uint_t>(b.index().value) }));
    EXPECT_TRUE(std::ranges::equal(rhs_rows.columns(), schema_of(register_rhs)));
    EXPECT_TRUE(kr::dl::semantics::evaluate<Kind>(role_register_rhs, bound).rows().empty());
    registers.concept_values[0] = b.index();
    registers.role_values[0] = ::cista::pair(b.index(), c.index());
    argument_values.concept_arguments[0] = b_set.index();
    auto rebound = make_bound();
    storage.reset_dynamic();
    EXPECT_TRUE(std::ranges::equal(kr::dl::semantics::evaluate<Kind>(fixed, rebound).rows(), fixed_rows.rows()));
    EXPECT_EQ(kr::dl::semantics::evaluate<Kind>(register_count, rebound).value(), 0);
    EXPECT_TRUE(kr::dl::semantics::evaluate<Kind>(argument, rebound).rows().empty());
    EXPECT_TRUE(kr::dl::semantics::evaluate<Kind>(role_register, rebound).rows().empty());
    EXPECT_TRUE(kr::dl::semantics::evaluate<Kind>(register_rhs, rebound).rows().empty());
    // Reordered shared columns are matched by label, not by their position in either operand.
    const auto rhs_role_rows = kr::dl::semantics::evaluate<Kind>(role_register_rhs, rebound);
    EXPECT_EQ(rhs_role_rows.rows().size(), 1);
    EXPECT_TRUE(rhs_role_rows.contains(std::array<ygg::Value, 3> { ygg::encode_value<ygg::uint_t>(b.index().value),
                                                                   ygg::encode_value<ygg::uint_t>(c.index().value),
                                                                   ygg::encode_value<ygg::uint_t>(a.index().value) }));
    EXPECT_TRUE(std::ranges::equal(rhs_role_rows.columns(), schema_of(role_register_rhs)));
    EXPECT_TRUE(caches.find(false, register_count).has_value());
    EXPECT_FALSE(caches.find(true, register_count).has_value());

    registers.concept_values[0].reset();
    registers.role_values[0].reset();
    argument_values.concept_arguments[0] = a_set.index();
    auto cleared = make_bound();
    storage.reset_dynamic();
    EXPECT_EQ(kr::dl::semantics::evaluate<Kind>(register_count, cleared).value(), 0);
    EXPECT_EQ(kr::dl::semantics::evaluate<Kind>(argument, cleared).rows().size(), 1);
    EXPECT_TRUE(kr::dl::semantics::evaluate<Kind>(role_register, cleared).rows().empty());
    EXPECT_TRUE(kr::dl::semantics::evaluate<Kind>(register_rhs, cleared).rows().empty());
    EXPECT_TRUE(kr::dl::semantics::evaluate<Kind>(role_register_rhs, cleared).rows().empty());
    urd::visit_view(bound.registers(), [&](const auto& values) { EXPECT_EQ(values.template values<kr::dl::ConceptTag>()[0].value().index(), a.index()); });
    EXPECT_EQ(bound.arguments().template arguments<kr::dl::ConceptTag>()[0].index(), a_set.index());
    urd::visit_view(rebound.registers(), [&](const auto& values) { EXPECT_EQ(values.template values<kr::dl::ConceptTag>()[0].value().index(), b.index()); });
    EXPECT_EQ(rebound.arguments().template arguments<kr::dl::ConceptTag>()[0].index(), b_set.index());
}

template<tyr::TaskKind Kind>
void check_query_object_views()
{
    const auto execution = ygg::ExecutionContext::create(1);
    auto lifted = tyr::planning::Task<tyr::LiftedTag>::create(tyr::formalism::Parser(R"(
(define (domain query-objects)
  (:requirements :strips)
  (:constants parent)
  (:predicates (fixed ?x ?y)))
)",
                                                                                     "query-objects-domain.pddl")
                                                                  .parse_task(R"(
(define (problem query-objects-task)
  (:domain query-objects)
  (:objects local)
  (:init (fixed parent local))
  (:goal (fixed parent local)))
)",
                                                                              "query-objects-task.pddl"));
    const auto task = [&]
    {
        if constexpr (std::same_as<Kind, tyr::GroundTag>)
            return lifted->instantiate_ground_task(*execution).task;
        else
            return lifted;
    }();
    ASSERT_TRUE(task);
    const auto search = datasets::TaskSearchContext<Kind>::create(task, execution);
    const auto state = search->state_repository->share(search->state_repository->initial_state(*search->axiom_evaluator));
    auto constructors = std::make_shared<kr::dl::ConstructorRepository>(task->repository());
    auto denotations = kr::dl::semantics::DenotationRepository(task->repository());
    auto builder = kr::dl::semantics::Builder {};
    auto storage = kr::dl::semantics::EvaluationStorage(denotations);
    auto arguments = urd::data<kr::dl::semantics::CallArguments> {};
    auto registers = urd::data<kr::dl::semantics::RegisterValues> {};
    auto context =
        kr::dl::semantics::StateEvaluationContext<Kind>(state, builder, storage, denotations.insert(arguments).first, denotations.insert(registers).first);
    const auto query = parse_query(R"((q_atomic_state "fixed" (x y)))", task->domain().domain(), *constructors);
    const auto constant = task->task().domain().constants()[0];
    const auto local = task->task().objects()[0];
    ASSERT_NE(&constant.context(), &local.context());
    const auto raw = std::vector { constant.index(), local.index() };
    const auto result = kr::dl::semantics::evaluate<Kind>(query, context);
    ASSERT_EQ(result.rows().size(), 1);
    EXPECT_EQ(&result.context(), &storage.denotation_repository(true).relation_repository());
    // Rows hold raw object indices; the relation repository cannot resolve them.
    const auto row = result.row(0);
    static_assert(std::same_as<decltype(ygg::decode_value<ygg::uint_t>(row.value(0))), ygg::uint_t>);
    EXPECT_TRUE(std::ranges::equal(object_values(row), raw));
    EXPECT_TRUE(result.contains(
        std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(constant.index().value), ygg::encode_value<ygg::uint_t>(local.index().value) }));

    storage.reset_dynamic();
    EXPECT_TRUE(std::ranges::equal(object_values(row), raw));
    EXPECT_EQ(kr::dl::semantics::evaluate<Kind>(query, context), result);
    storage.reset_all();
    const auto rebuilt = kr::dl::semantics::evaluate<Kind>(query, context);
    ASSERT_EQ(rebuilt.rows().size(), 1);
    EXPECT_TRUE(std::ranges::equal(object_values(rebuilt.row(0)), raw));
}

}  // namespace

TEST(RunirQueries, GroundQueryRowsResolveCanonicalObjectViews) { check_query_object_views<tyr::GroundTag>(); }

TEST(RunirQueries, LiftedQueryRowsResolveCanonicalObjectViews) { check_query_object_views<tyr::LiftedTag>(); }

namespace
{
/// The previous evaluation: min_distance over fully evaluated sources, edges, and targets.
template<tyr::TaskKind Kind, typename Context>
ygg::uint_t reference_distance(kr::dl::ConstructorView<kr::dl::NumericalTag> numerical, Context& context)
{
    return std::visit(
        [&]<typename Concrete>(Concrete concrete) -> ygg::uint_t
        {
            if constexpr (DistanceView<Concrete>)
            {
                const auto& plan = concrete.plan();
                auto children = context.child_context();
                const auto relation = [&](auto argument, auto columns)
                { return std::visit([&](auto child) { return kr::dl::semantics::detail::evaluate_relation<Kind>(child, columns, children); }, argument); };
                const auto sources = relation(concrete.sources(), plan.source_columns);
                const auto edges = relation(concrete.edges(), plan.edge_columns);
                const auto targets = relation(concrete.targets(), plan.target_columns);
                auto scratch = ygg::FreeScratchRelations();
                auto distances = scratch.draw(plan.output_columns);
                auto workspace = runir::kr::relational::DistanceWorkspace(plan);
                return runir::kr::relational::min_distance(sources, edges, targets, plan, *distances, workspace);
            }
            else
                throw std::logic_error("reference_distance expects n_distance");
        },
        numerical.variant());
}

}  // namespace

TEST(RunirQueries, CachingAndBuilderRenameLifetime) { check_cached_queries(); }

TEST(RunirQueries, GroundQueryCacheInvalidatesRegistersAndArguments) { check_query_cache_across_bindings<tyr::GroundTag>(); }

TEST(RunirQueries, LiftedQueryCacheInvalidatesRegistersAndArguments) { check_query_cache_across_bindings<tyr::LiftedTag>(); }

TEST(RunirQueries, StaticnessIsInferredAndSerializedWithoutChangingIdentity)
{
    const auto search = query_search_context<tyr::GroundTag>();
    const auto domain = search->task->domain().domain();
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(search->task->repository());
    const auto fixed = std::string(R"((q_atomic_state "fixed" (x y z)))");
    const auto triple = std::string(R"((q_atomic_state "triple" (x y z)))");
    const auto cases = urd::Store<urd::sequence<std::pair<std::string, bool>>> {
        { fixed, true },
        { triple, false },
        { R"((q_atomic_state "copied" (x y z)))", false },
        { R"((q_atomic_goal "triple" true (x y z)))", true },
        { R"((q_atomic_goal "triple" false (x y z)))", true },
        { "(q_join " + fixed + " " + fixed + ")", true },
        { "(q_join " + fixed + " " + triple + ")", false },
        { "(q_project () " + fixed + ")", true },
        { "(q_rename (a b c) " + triple + ")", false },
        { "(q_select_equal y z " + fixed + ")", true },
        { "(q_select_value x \"a\" " + triple + ")", false },
        { "(q_union " + fixed + " " + fixed + ")", true },
        { "(q_difference " + fixed + " " + triple + ")", false },
        { R"((q_concept x (c_top)))", true },
        { R"((q_concept x (c_register 0)))", false },
        { R"((q_concept x (c_argument 0)))", false },
        { R"((q_role (x y) (r_atomic_state "edge")))", true },
        { R"((q_role (x y) (r_register 0)))", false },
        { R"((q_role (x y) (r_argument 0)))", false },
    };
    const auto check_metadata = [&](auto expression, bool expected)
    {
        EXPECT_EQ(expression.is_static(), expected);
        check_relocated_data(*(*repository)[expression.index()], [&](const auto& decoded) { EXPECT_EQ(decoded.is_static, expected); });
        const auto& stored = *(*repository)[expression.index()];
        auto stale = std::remove_cvref_t<decltype(stored)>(stored.variant, !expected);
        EXPECT_EQ(stale, *(*repository)[expression.index()]);
        using Data = std::remove_cvref_t<decltype(stale)>;
        EXPECT_EQ(urd::Hash<Data>()(stale), urd::Hash<Data>()(*(*repository)[expression.index()]));
        const auto [same, created] = repository->insert(stale);
        EXPECT_FALSE(created);
        EXPECT_EQ(same.index(), expression.index());
        EXPECT_EQ(stale.is_static, expected);
        urd::clear_fields(stale);
        EXPECT_FALSE(stale.is_static);
    };
    for (const auto& [description, expected] : cases)
    {
        SCOPED_TRACE(description);
        check_metadata(parse_query(description, domain, *repository), expected);
        check_metadata(kr::features::dl::parse_numerical("(n_count " + description + ")", domain, *repository), expected);
    }
    EXPECT_TRUE(kr::features::dl::parse_concept("(c_project x " + fixed + ")", domain, *repository).is_static());
    EXPECT_FALSE(kr::features::dl::parse_concept("(c_project x " + triple + ")", domain, *repository).is_static());
    EXPECT_TRUE(kr::features::dl::parse_role(R"((r_reflexive_transitive_closure (r_atomic_state "edge")))", domain, *repository).is_static());
    EXPECT_FALSE(kr::features::dl::parse_role(R"((r_reflexive_transitive_closure (r_register 0)))", domain, *repository).is_static());
    EXPECT_TRUE(kr::features::dl::parse_boolean("(b_nonempty " + fixed + ")", domain, *repository).is_static());
    EXPECT_TRUE(kr::features::dl::parse_boolean("(b_nonempty (q_generic_join (x y z) (x y z) " + fixed + " " + fixed + "))", domain, *repository).is_static());
    EXPECT_FALSE(kr::features::dl::parse_boolean("(b_nonempty (q_generic_join (x y z) (x y z) " + fixed + " " + triple + "))", domain, *repository).is_static());
    EXPECT_TRUE(kr::features::dl::parse_boolean("(b_nonempty (q_empty (x)))", domain, *repository).is_static());
    EXPECT_FALSE(kr::features::dl::parse_boolean("(b_nonempty " + triple + ")", domain, *repository).is_static());
}

TEST(RunirQueries, CachedRenameSharesRowsWithoutChangingSchemasAndHandlesNullaryJoins)
{
    const auto search = query_search_context<tyr::GroundTag>();
    const auto state = search->state_repository->share(search->state_repository->initial_state(*search->axiom_evaluator));
    const auto domain = search->task->domain().domain();
    auto repository = std::make_shared<kr::dl::ConstructorRepository>(search->task->repository());
    auto builder = kr::dl::semantics::Builder();
    auto denotations = kr::dl::semantics::DenotationRepository(search->task->repository());
    auto storage = kr::dl::semantics::EvaluationStorage(denotations);
    auto& caches = storage.caches();
    auto empty_arguments = urd::data<kr::dl::semantics::CallArguments>();
    auto registers = urd::data<kr::dl::semantics::RegisterValues>();
    registers.concept_values.resize(1);
    registers.role_values.resize(1);
    auto context = kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>(state,
                                                                             builder,
                                                                             storage,
                                                                             denotations.insert(empty_arguments).first,
                                                                             denotations.insert(registers).first);
    const auto description = std::string(R"((q_atomic_state "fixed" (x y z)))");
    const auto query = parse_query(description, domain, *repository);
    const auto renamed = parse_query("(q_rename (u v w) " + description + ")", domain, *repository);
    const auto nested = parse_query("(q_rename (p q r) (q_rename (u v w) " + description + "))", domain, *repository);
    const auto original_rows = kr::dl::semantics::evaluate<tyr::GroundTag>(query, context);
    const auto renamed_rows = kr::dl::semantics::evaluate<tyr::GroundTag>(renamed, context);
    const auto nested_rows = kr::dl::semantics::evaluate<tyr::GroundTag>(nested, context);
    EXPECT_TRUE(std::ranges::equal(renamed_rows.rows(), original_rows.rows()));
    EXPECT_TRUE(std::ranges::equal(nested_rows.rows(), original_rows.rows()));
    EXPECT_TRUE(std::ranges::equal(kr::dl::semantics::evaluate<tyr::GroundTag>(renamed, context).rows(), original_rows.rows()));
    EXPECT_TRUE(std::ranges::equal(original_rows.columns(), schema_of(query)));
    EXPECT_TRUE(std::ranges::equal(renamed_rows.columns(), schema_of(renamed)));
    EXPECT_TRUE(std::ranges::equal(nested_rows.columns(), schema_of(nested)));
    EXPECT_FALSE(std::ranges::equal(original_rows.columns(), renamed_rows.columns()));

    const auto truth = parse_query("(q_project () " + description + ")", domain, *repository);
    const auto true_rows = kr::dl::semantics::evaluate<tyr::GroundTag>(truth, context);
    EXPECT_TRUE(true_rows.columns().empty());
    EXPECT_EQ(true_rows.rows().size(), 1);
    const auto true_join = parse_query("(q_join " + description + " (q_project () " + description + "))", domain, *repository);
    const auto false_join = parse_query("(q_join " + description + " (q_atomic_state \"missing\" ()))", domain, *repository);
    EXPECT_EQ(kr::dl::semantics::evaluate<tyr::GroundTag>(true_join, context).rows().size(), original_rows.rows().size());
    EXPECT_TRUE(kr::dl::semantics::evaluate<tyr::GroundTag>(false_join, context).rows().empty());
    EXPECT_TRUE(std::ranges::equal(kr::dl::semantics::evaluate<tyr::GroundTag>(query, context).columns(), schema_of(query)));

    auto raw_rename_data = urd::data<kr::dl::Query<kr::dl::QueryRenameTag>>();
    raw_rename_data.operand = query.index();
    for (const auto column : columns_of(query))
        raw_rename_data.columns.push_back(column.index());
    std::swap(raw_rename_data.columns.front(), raw_rename_data.columns.back());
    auto raw_wrapper = urd::data<kr::dl::Query<>>(repository->insert(raw_rename_data).first.index(), false);
    const auto raw = repository->insert(raw_wrapper).first;
    // is_static is derived by preparation from the static operand, whatever the hand-built record says.
    EXPECT_TRUE(raw.is_static());
    const auto raw_rows = kr::dl::semantics::evaluate<tyr::GroundTag>(raw, context);
    EXPECT_TRUE(std::ranges::equal(raw_rows.rows(), original_rows.rows()));
    EXPECT_TRUE(caches.find_query(true, raw).has_value());

    auto raw_nested_data = urd::data<kr::dl::Query<kr::dl::QueryRenameTag>>();
    raw_nested_data.operand = raw.index();
    for (const auto column : columns_of(nested))
        raw_nested_data.columns.push_back(column.index());
    auto raw_nested_wrapper = urd::data<kr::dl::Query<>>(repository->insert(raw_nested_data).first.index(), false);
    const auto raw_nested = repository->insert(raw_nested_wrapper).first;
    EXPECT_TRUE(raw_nested.is_static());
    const auto raw_nested_rows = kr::dl::semantics::evaluate<tyr::GroundTag>(raw_nested, context);
    EXPECT_TRUE(std::ranges::equal(raw_nested_rows.rows(), original_rows.rows()));
    EXPECT_TRUE(std::ranges::equal(raw_nested_rows.columns(), schema_of(raw_nested)));
    EXPECT_TRUE(std::ranges::equal(raw_rows.columns(), schema_of(raw)));
    EXPECT_TRUE(std::ranges::equal(original_rows.columns(), schema_of(query)));
    EXPECT_TRUE(caches.find_query(true, raw_nested).has_value());

    storage.reset_all();
    EXPECT_FALSE(caches.find_query(true, raw).has_value());
    EXPECT_FALSE(caches.find_query(true, raw_nested).has_value());
    EXPECT_FALSE(caches.find_query(true, query).has_value());
    const auto rebuilt_nested = kr::dl::semantics::evaluate<tyr::GroundTag>(raw_nested, context);
    EXPECT_EQ(rebuilt_nested.rows().size(), 2);
    EXPECT_TRUE(std::ranges::equal(rebuilt_nested.columns(), schema_of(raw_nested)));
    EXPECT_TRUE(std::ranges::equal(rebuilt_nested.rows(), kr::dl::semantics::evaluate<tyr::GroundTag>(query, context).rows()));
    EXPECT_TRUE(caches.find_query(true, raw_nested).has_value());
    const auto rebuilt = kr::dl::semantics::evaluate<tyr::GroundTag>(raw, context);
    EXPECT_EQ(rebuilt.rows().size(), 2);
    EXPECT_TRUE(std::ranges::equal(rebuilt.columns(), schema_of(raw)));
    EXPECT_TRUE(std::ranges::equal(rebuilt.rows(), kr::dl::semantics::evaluate<tyr::GroundTag>(query, context).rows()));
    EXPECT_TRUE(caches.find_query(true, raw).has_value());
}

TEST(RunirQueries, QueryResultIdentityIncludesOrderedSchemaAndUnorderedRows)
{
    const auto search = query_search_context<tyr::GroundTag>();
    auto denotations = kr::dl::semantics::DenotationRepository(search->task->repository());
    auto& repository = denotations.relation_repository();
    auto dl_builder = kr::dl::semantics::Builder();
    using Row = std::array<ObjectIndex, 2>;
    const auto intern = [&](std::array<ColumnIndex, 2> columns, std::array<Row, 2> rows)
    {
        auto relations = ygg::FreeScratchRelations();
        auto result = relations.draw(std::array { ygg::ColumnLayout { columns[0], ygg::type_id<urd::index<tyr::formalism::Object>> },
                                                  ygg::ColumnLayout { columns[1], ygg::type_id<urd::index<tyr::formalism::Object>> } });
        for (const auto& row : rows)
            result->insert(std::array<ygg::Value, 2> { ygg::encode_value<ygg::uint_t>(row[0].value), ygg::encode_value<ygg::uint_t>(row[1].value) });
        return denotations.relation_repository().view(urd::copy(result->view(), denotations.relation_repository(), dl_builder.relations()));
    };
    const auto columns = std::array<ColumnIndex, 2> { ColumnIndex(0), ColumnIndex(1) };
    const auto rows = std::array<Row, 2> { Row { ObjectIndex(2), ObjectIndex(3) }, Row { ObjectIndex(4), ObjectIndex(5) } };
    const auto first = intern(columns, rows);
    EXPECT_EQ(intern(columns, rows), first);
    EXPECT_NE(intern({ ColumnIndex(1), ColumnIndex(0) }, rows), first);
    EXPECT_EQ(intern(columns, { rows[1], rows[0] }), first);
    EXPECT_EQ(repository.template size<ygg::Relation<ygg::Schema>>(), 2);

    auto renamed_columns = std::array { ygg::ColumnLayout { ColumnIndex(6), ygg::type_id<urd::index<tyr::formalism::Object>> },
                                        ygg::ColumnLayout { ColumnIndex(7), ygg::type_id<urd::index<tyr::formalism::Object>> } };
    const auto renamed = kr::dl::semantics::rename(denotations, first, renamed_columns, dl_builder);
    renamed_columns[0].label = ColumnIndex(99);
    EXPECT_EQ(renamed.columns()[0].label, ColumnIndex(6));
    EXPECT_TRUE(std::ranges::equal(renamed.rows(), first.rows()));
    EXPECT_NE(renamed, first);
    EXPECT_EQ(kr::dl::semantics::rename(denotations,
                                        renamed,
                                        std::array { ygg::ColumnLayout { columns[0], ygg::type_id<urd::index<tyr::formalism::Object>> },
                                                     ygg::ColumnLayout { columns[1], ygg::type_id<urd::index<tyr::formalism::Object>> } },
                                        dl_builder),
              first);
}

TEST(RunirQueries, PersistentRenameSurvivesIntermediateResetAndConstructorRelease)
{
    const auto search = query_search_context<tyr::GroundTag>();
    const auto state = search->state_repository->share(search->state_repository->initial_state(*search->axiom_evaluator));
    const auto domain = search->task->domain().domain();
    auto constructors = std::make_shared<kr::dl::ConstructorRepository>(search->task->repository());
    auto builder = kr::dl::semantics::Builder {};
    auto denotations = kr::dl::semantics::DenotationRepository(search->task->repository());
    auto intermediates = kr::dl::semantics::EvaluationStorage(denotations);
    auto output_memo = kr::dl::semantics::DenotationCaches {};
    auto arguments = urd::data<kr::dl::semantics::CallArguments> {};
    auto registers = urd::data<kr::dl::semantics::RegisterValues> {};
    auto context = kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>(state,
                                                                             builder,
                                                                             output_memo,
                                                                             denotations,
                                                                             intermediates,
                                                                             denotations.insert(arguments).first,
                                                                             denotations.insert(registers).first);
    const auto expression = parse_query(R"((q_rename (a b c) (q_atomic_state "triple" (x y z))))", domain, *constructors);
    const auto result = kr::dl::semantics::evaluate<tyr::GroundTag>(expression, context);
    ASSERT_EQ(result.rows().size(), 4);
    const auto schema = column_labels(result.columns());
    const auto first = object_values(result.row(0));
    intermediates.reset_all();
    EXPECT_EQ(kr::dl::semantics::evaluate<tyr::GroundTag>(expression, context), result);
    output_memo.reset_all();
    constructors->clear();
    EXPECT_EQ(result.rows().size(), 4);
    EXPECT_EQ(column_labels(result.columns()), schema);
    EXPECT_EQ(object_values(result.row(0)), first);
}

}  // namespace runir::tests
