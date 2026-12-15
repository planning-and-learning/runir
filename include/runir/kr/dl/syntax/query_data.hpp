// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_QUERY_DATA_HPP_
#define RUNIR_KR_DL_SYNTAX_QUERY_DATA_HPP_

#include "runir/kr/dl/declarations.hpp"

#include <boost/mp11.hpp>
#include <cista/containers/string.h>
#include <cista/containers/variant.h>
#include <cstddef>
#include <optional>
#include <runir/kr/datalog/declarations.hpp>
#include <runir/kr/relational/semantics/generic_join_plan_data.hpp>
#include <runir/kr/relational/semantics/plan_data.hpp>
#include <tuple>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::kr::dl
{

/// The concrete query a query holds: one of the query constructors.
using QueryVariant = urd::index_variant<boost::mp11::mp_transform<Query, QueryConstructorTags>>;

}  // namespace runir::kr::dl

namespace urd
{

template<>
struct data<runir::kr::dl::QueryColumn>
{
    urd::key<runir::kr::dl::QueryColumn> index;
    urd::flat_string name {};

    data() = default;

    explicit data(urd::flat_string name_) : index(), name(std::move(name_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &data::name>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::QueryColumn> key() const noexcept { return urd::key<runir::kr::dl::QueryColumn>(index); }
};

// A query's derived fields (its schema, or its columns and plan, and a query's is_static) are computed from its other
// fields and its children before it is interned (detail::prepare). They are stored, but do not identify it.
template<>
struct data<runir::kr::dl::Query<void>>
{
    urd::key<runir::kr::dl::Query<>> index;
    runir::kr::dl::QueryVariant variant;
    bool is_static = false;

    data() = default;

    data(runir::kr::dl::QueryVariant variant_, bool is_static_) : index(), variant(std::move(variant_)), is_static(is_static_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &data::variant>, urd::field<"is_static", &data::is_static>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::variant> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<>> key() const noexcept { return urd::key<runir::kr::dl::Query<>>(index); }
};

template<typename T>
struct data<runir::kr::dl::Query<runir::kr::dl::AtomicStateTag<T>>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::AtomicStateTag<T>>> index;
    urd::index<tyr::formalism::Predicate<T>> predicate {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<tyr::formalism::Predicate<T>> predicate_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        predicate(predicate_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"predicate", &data::predicate>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::predicate, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::AtomicStateTag<T>>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::AtomicStateTag<T>>>(index); }
};

template<typename T>
struct data<runir::kr::dl::Query<runir::kr::dl::AtomicGoalTag<T>>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::AtomicGoalTag<T>>> index;
    urd::index<tyr::formalism::Predicate<T>> predicate {};
    bool polarity {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<tyr::formalism::Predicate<T>> predicate_,
         bool polarity_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        predicate(predicate_),
        polarity(polarity_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"predicate", &data::predicate>,
                           urd::field<"polarity", &data::polarity>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"schema", &data::schema>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::predicate, &data::polarity, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::AtomicGoalTag<T>>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::AtomicGoalTag<T>>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryConceptTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryConceptTag>> index;
    urd::index<runir::kr::dl::Constructor<runir::kr::dl::ConceptTag>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<runir::kr::dl::Constructor<runir::kr::dl::ConceptTag>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryConceptTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryConceptTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryBooleanTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryBooleanTag>> index;
    urd::index<runir::kr::dl::Constructor<runir::kr::dl::BooleanTag>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<runir::kr::dl::Constructor<runir::kr::dl::BooleanTag>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryBooleanTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryBooleanTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryNumericalTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryNumericalTag>> index;
    urd::index<runir::kr::dl::Constructor<runir::kr::dl::NumericalTag>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<runir::kr::dl::Constructor<runir::kr::dl::NumericalTag>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryNumericalTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryNumericalTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryRoleTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryRoleTag>> index;
    urd::index<runir::kr::dl::Constructor<runir::kr::dl::RoleTag>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<runir::kr::dl::Constructor<runir::kr::dl::RoleTag>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryRoleTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryRoleTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryJoinTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryJoinTag>> index;
    urd::index<runir::kr::dl::Query<>> left_operand {};
    urd::index<runir::kr::dl::Query<>> right_operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::JoinPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::dl::Query<>> left_operand_,
         urd::index<runir::kr::dl::Query<>> right_operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::JoinPlan> plan_) :
        index(),
        left_operand(left_operand_),
        right_operand(right_operand_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"left_operand", &data::left_operand>,
                           urd::field<"right_operand", &data::right_operand>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::left_operand, &data::right_operand> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryJoinTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryJoinTag>>(index); }
};

template<typename Tag>
    requires boost::mp11::mp_set_contains<runir::kr::dl::QuerySetTags, Tag>::value
struct data<runir::kr::dl::Query<Tag>>
{
    urd::key<runir::kr::dl::Query<Tag>> index;
    urd::index<runir::kr::dl::Query<>> left_operand {};
    urd::index<runir::kr::dl::Query<>> right_operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::SetPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::dl::Query<>> left_operand_,
         urd::index<runir::kr::dl::Query<>> right_operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::SetPlan> plan_) :
        index(),
        left_operand(left_operand_),
        right_operand(right_operand_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"left_operand", &data::left_operand>,
                           urd::field<"right_operand", &data::right_operand>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::left_operand, &data::right_operand> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<Tag>> key() const noexcept { return urd::key<runir::kr::dl::Query<Tag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryProjectTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryProjectTag>> index;
    urd::index<runir::kr::dl::Query<>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::ProjectionPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::dl::Query<>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::ProjectionPlan> plan_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"plan", &data::plan>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryProjectTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryProjectTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryRenameTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryRenameTag>> index;
    urd::index<runir::kr::dl::Query<>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<runir::kr::dl::Query<>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryRenameTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryRenameTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QuerySelectEqualTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QuerySelectEqualTag>> index;
    urd::index<runir::kr::dl::Query<>> operand {};
    urd::index<runir::kr::dl::QueryColumn> left_column {};
    urd::index<runir::kr::dl::QueryColumn> right_column {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::SelectEqualPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::dl::Query<>> operand_,
         urd::index<runir::kr::dl::QueryColumn> left_column_,
         urd::index<runir::kr::dl::QueryColumn> right_column_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::SelectEqualPlan> plan_) :
        index(),
        operand(operand_),
        left_column(left_column_),
        right_column(right_column_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &data::operand>,
                           urd::field<"left_column", &data::left_column>,
                           urd::field<"right_column", &data::right_column>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::left_column, &data::right_column> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QuerySelectEqualTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QuerySelectEqualTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QuerySelectValueTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QuerySelectValueTag>> index;
    urd::index<runir::kr::dl::Query<>> operand {};
    urd::index<runir::kr::dl::QueryColumn> column {};
    urd::index<tyr::formalism::Object> object {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::SelectValuePlan> plan {};

    data() = default;

    data(urd::index<runir::kr::dl::Query<>> operand_,
         urd::index<runir::kr::dl::QueryColumn> column_,
         urd::index<tyr::formalism::Object> object_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::SelectValuePlan> plan_) :
        index(),
        operand(operand_),
        column(column_),
        object(object_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &data::operand>,
                           urd::field<"column", &data::column>,
                           urd::field<"object", &data::object>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::column, &data::object> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QuerySelectValueTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QuerySelectValueTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryGenericJoinTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryGenericJoinTag>> index;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Query<>>>, urd::flat> args {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> variable_order {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> output_order {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::GenericJoinPlan> plan {};

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::dl::Query<>>>, urd::flat> args_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> variable_order_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> output_order_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::GenericJoinPlan> plan_) :
        index(),
        args(std::move(args_)),
        variable_order(std::move(variable_order_)),
        output_order(std::move(output_order_)),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"args", &data::args>,
                           urd::field<"variable_order", &data::variable_order>,
                           urd::field<"output_order", &data::output_order>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::args, &data::variable_order, &data::output_order> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryGenericJoinTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryGenericJoinTag>>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryEmptyTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryEmptyTag>> index;
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"columns", &data::columns>, urd::field<"schema", &data::schema>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryEmptyTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryEmptyTag>>(index); }
};

template<runir::kr::dl::ConceptOrRoleTag Category>
struct data<runir::kr::dl::QueryProjection<Category>>
{
    urd::key<runir::kr::dl::QueryProjection<Category>> index;
    urd::index<runir::kr::dl::Query<>> operand {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::data<runir::kr::relational::ProjectionPlan> plan {};

    data() = default;

    data(urd::index<runir::kr::dl::Query<>> operand_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::data<runir::kr::relational::ProjectionPlan> plan_) :
        index(),
        operand(operand_),
        columns(std::move(columns_)),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"columns", &data::columns>, urd::field<"plan", &data::plan>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::QueryProjection<Category>> key() const noexcept { return urd::key<runir::kr::dl::QueryProjection<Category>>(index); }
};

/// A Datalog program over the repository's ProgramRepository whose input slot s reads the rows of inputs[s].
template<>
struct data<runir::kr::dl::DatalogProgram>
{
    urd::key<runir::kr::dl::DatalogProgram> index;
    ygg::uint_t program {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::Query<>>>, urd::flat> inputs {};
    /// The heads that features read (q_head); only these are evaluated, so the others may be evaluated partially.
    urd::Store<urd::sequence<ygg::uint_t>, urd::flat> outputs {};
    /// Derived on insertion: whether every input is static.
    bool is_static = false;

    data() = default;

    data(ygg::uint_t program_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::Query<>>>, urd::flat> inputs_,
         urd::Store<urd::sequence<ygg::uint_t>, urd::flat> outputs_,
         bool is_static_) :
        index(),
        program(program_),
        inputs(std::move(inputs_)),
        outputs(std::move(outputs_)),
        is_static(is_static_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"program", &data::program>,
                           urd::field<"inputs", &data::inputs>,
                           urd::field<"outputs", &data::outputs>,
                           urd::field<"is_static", &data::is_static>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::program, &data::inputs, &data::outputs> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::DatalogProgram> key() const noexcept { return urd::key<runir::kr::dl::DatalogProgram>(index); }
};

template<>
struct data<runir::kr::dl::Query<runir::kr::dl::QueryHeadTag>>
{
    urd::key<runir::kr::dl::Query<runir::kr::dl::QueryHeadTag>> index;
    urd::index<runir::kr::dl::DatalogProgram> program {};
    ygg::uint_t relation {};
    urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns {};
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema {};

    data() = default;

    data(urd::index<runir::kr::dl::DatalogProgram> program_,
         ygg::uint_t relation_,
         urd::Store<urd::sequence<urd::index<runir::kr::dl::QueryColumn>>, urd::flat> columns_,
         urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> schema_) :
        index(),
        program(program_),
        relation(relation_),
        columns(std::move(columns_)),
        schema(std::move(schema_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"program", &data::program>,
                           urd::field<"relation", &data::relation>,
                           urd::field<"columns", &data::columns>,
                           urd::field<"schema", &data::schema>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::program, &data::relation, &data::columns> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::dl::Query<runir::kr::dl::QueryHeadTag>> key() const noexcept
    { return urd::key<runir::kr::dl::Query<runir::kr::dl::QueryHeadTag>>(index); }
};

}  // namespace urd

#endif
