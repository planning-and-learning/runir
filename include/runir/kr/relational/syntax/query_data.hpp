// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_SYNTAX_QUERY_DATA_HPP_
#define RUNIR_KR_RELATIONAL_SYNTAX_QUERY_DATA_HPP_

#include "runir/kr/relational/declarations.hpp"
#include "runir/kr/relational/semantics/distance_plan_data.hpp"
#include "runir/kr/relational/semantics/generic_join_plan_data.hpp"
#include "yggdrasil/formalism/values.hpp"

#include <array>
#include <boost/mp11.hpp>
#include <cista/containers/variant.h>
#include <cista/containers/vector.h>
#include <concepts>
#include <cstddef>
#include <ranges>
#include <span>
#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace urd
{
template<>
struct data<runir::kr::relational::Query<>>
{
    urd::key<runir::kr::relational::Query<>> index;
    urd::index_variant<boost::mp11::mp_transform<runir::kr::relational::Query, runir::kr::relational::QueryConstructorTags>> variant;

    data() = default;

    explicit data(urd::index_variant<boost::mp11::mp_transform<runir::kr::relational::Query, runir::kr::relational::QueryConstructorTags>> variant_) :
        index(),
        variant(std::move(variant_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &data::variant>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<>> key() const noexcept { return urd::key<runir::kr::relational::Query<>>(index); }
};

template<>
struct data<runir::kr::relational::Query<runir::kr::relational::QueryInputTag>>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryInputTag>> index;
    size_t input_slot = 0;
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> columns;

    data() = default;

    data(size_t input_slot_, std::span<const ygg::ColumnLayout> columns_) : input_slot(input_slot_) { columns.assign(columns_.begin(), columns_.end()); }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"input_slot", &data::input_slot>, urd::field<"columns", &data::columns>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<runir::kr::relational::QueryInputTag>> key() const noexcept
    { return urd::key<runir::kr::relational::Query<runir::kr::relational::QueryInputTag>>(index); }
};

template<>
struct data<runir::kr::relational::Query<runir::kr::relational::QueryEmptyTag>>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryEmptyTag>> index;
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> columns;

    data() = default;

    explicit data(std::span<const ygg::ColumnLayout> columns_) { columns.assign(columns_.begin(), columns_.end()); }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"columns", &data::columns>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<runir::kr::relational::QueryEmptyTag>> key() const noexcept
    { return urd::key<runir::kr::relational::Query<runir::kr::relational::QueryEmptyTag>>(index); }
};

// Prepared schemas and positions are serialized but do not define operator identity.
template<typename Tag>
    requires boost::mp11::mp_set_contains<runir::kr::relational::QueryJoinTags, Tag>::value
struct data<runir::kr::relational::Query<Tag>>
{
    urd::key<runir::kr::relational::Query<Tag>> index;
    urd::index<runir::kr::relational::Query<>> left_operand;
    urd::index<runir::kr::relational::Query<>> right_operand;
    urd::data<runir::kr::relational::JoinPlan> plan;

    data() = default;

    data(urd::index<runir::kr::relational::Query<>> left_operand_,
         urd::index<runir::kr::relational::Query<>> right_operand_,
         urd::data<runir::kr::relational::JoinPlan> plan_) :
        left_operand(left_operand_),
        right_operand(right_operand_),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::
            Fields<urd::field<"left_operand", &data::left_operand>, urd::field<"right_operand", &data::right_operand>, urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::left_operand, &data::right_operand> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<Tag>> key() const noexcept { return urd::key<runir::kr::relational::Query<Tag>>(index); }
};

template<typename Tag>
    requires boost::mp11::mp_set_contains<runir::kr::relational::QuerySetTags, Tag>::value
struct data<runir::kr::relational::Query<Tag>>
{
    urd::key<runir::kr::relational::Query<Tag>> index;
    urd::index<runir::kr::relational::Query<>> left_operand;
    urd::index<runir::kr::relational::Query<>> right_operand;
    urd::data<runir::kr::relational::SetPlan> plan;

    data() = default;

    data(urd::index<runir::kr::relational::Query<>> left_operand_,
         urd::index<runir::kr::relational::Query<>> right_operand_,
         urd::data<runir::kr::relational::SetPlan> plan_) :
        left_operand(left_operand_),
        right_operand(right_operand_),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::
            Fields<urd::field<"left_operand", &data::left_operand>, urd::field<"right_operand", &data::right_operand>, urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::left_operand, &data::right_operand> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<Tag>> key() const noexcept { return urd::key<runir::kr::relational::Query<Tag>>(index); }
};

template<>
struct data<runir::kr::relational::Query<runir::kr::relational::QueryProjectTag>>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryProjectTag>> index;
    urd::index<runir::kr::relational::Query<>> operand;
    urd::Store<urd::sequence<urd::index<ygg::Column>>, urd::flat> labels;
    urd::data<runir::kr::relational::ProjectionPlan> plan;

    data() = default;

    data(urd::index<runir::kr::relational::Query<>> operand_,
         std::span<const urd::index<ygg::Column>> labels_,
         urd::data<runir::kr::relational::ProjectionPlan> plan_) :
        operand(operand_),
        plan(std::move(plan_))
    { labels.assign(labels_.begin(), labels_.end()); }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"labels", &data::labels>, urd::field<"plan", &data::plan>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::labels> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<runir::kr::relational::QueryProjectTag>> key() const noexcept
    { return urd::key<runir::kr::relational::Query<runir::kr::relational::QueryProjectTag>>(index); }
};

template<>
struct data<runir::kr::relational::Query<runir::kr::relational::QueryRenameTag>>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryRenameTag>> index;
    urd::index<runir::kr::relational::Query<>> operand;
    urd::Store<urd::sequence<urd::index<ygg::Column>>, urd::flat> labels;
    urd::Store<urd::sequence<ygg::ColumnLayout>, urd::flat> columns;

    data() = default;

    data(urd::index<runir::kr::relational::Query<>> operand_, std::span<const urd::index<ygg::Column>> labels_, std::span<const ygg::ColumnLayout> columns_) :
        operand(operand_)
    {
        labels.assign(labels_.begin(), labels_.end());
        columns.assign(columns_.begin(), columns_.end());
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"labels", &data::labels>, urd::field<"columns", &data::columns>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::labels> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<runir::kr::relational::QueryRenameTag>> key() const noexcept
    { return urd::key<runir::kr::relational::Query<runir::kr::relational::QueryRenameTag>>(index); }
};

template<>
struct data<runir::kr::relational::Query<runir::kr::relational::QuerySelectEqualTag>>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QuerySelectEqualTag>> index;
    urd::index<runir::kr::relational::Query<>> operand;
    urd::index<ygg::Column> left_column;
    urd::index<ygg::Column> right_column;
    urd::data<runir::kr::relational::SelectEqualPlan> plan;

    data() = default;

    data(urd::index<runir::kr::relational::Query<>> operand_,
         urd::index<ygg::Column> left_column_,
         urd::index<ygg::Column> right_column_,
         urd::data<runir::kr::relational::SelectEqualPlan> plan_) :
        operand(operand_),
        left_column(left_column_),
        right_column(right_column_),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &data::operand>,
                           urd::field<"left_column", &data::left_column>,
                           urd::field<"right_column", &data::right_column>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::left_column, &data::right_column> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<runir::kr::relational::QuerySelectEqualTag>> key() const noexcept
    { return urd::key<runir::kr::relational::Query<runir::kr::relational::QuerySelectEqualTag>>(index); }
};

template<>
struct data<runir::kr::relational::Query<runir::kr::relational::QuerySelectValueTag>>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QuerySelectValueTag>> index;
    urd::index<runir::kr::relational::Query<>> operand;
    urd::index<ygg::Column> column;
    /// The constant's canonical value.
    ygg::Value constant = 0;
    /// The constant's type.
    ygg::TypeId constant_type {};
    urd::data<runir::kr::relational::SelectValuePlan> plan;

    data() = default;

    data(urd::index<runir::kr::relational::Query<>> operand_,
         urd::index<ygg::Column> column_,
         ygg::Value constant_,
         ygg::TypeId constant_type_,
         urd::data<runir::kr::relational::SelectValuePlan> plan_) :
        operand(operand_),
        column(column_),
        constant(constant_),
        constant_type(constant_type_),
        plan(std::move(plan_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"operand", &data::operand>,
                           urd::field<"column", &data::column>,
                           urd::field<"constant", &data::constant>,
                           urd::field<"constant_type", &data::constant_type>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operand, &data::column, &data::constant, &data::constant_type> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<runir::kr::relational::QuerySelectValueTag>> key() const noexcept
    { return urd::key<runir::kr::relational::Query<runir::kr::relational::QuerySelectValueTag>>(index); }
};

template<>
struct data<runir::kr::relational::Query<runir::kr::relational::QueryGenericJoinTag>>
{
    urd::key<runir::kr::relational::Query<runir::kr::relational::QueryGenericJoinTag>> index;
    urd::Store<urd::sequence<urd::index<runir::kr::relational::Query<>>>, urd::flat> inputs;
    urd::Store<urd::sequence<urd::index<ygg::Column>>, urd::flat> variable_order;
    urd::Store<urd::sequence<urd::index<ygg::Column>>, urd::flat> output_order;
    urd::data<runir::kr::relational::GenericJoinPlan> plan;

    data() = default;

    /// An empty output order is canonicalized on insertion.
    data(std::span<const urd::index<runir::kr::relational::Query<>>> inputs_,
         std::span<const urd::index<ygg::Column>> variable_order_,
         std::span<const urd::index<ygg::Column>> output_order_,
         urd::data<runir::kr::relational::GenericJoinPlan> plan_) :
        plan(std::move(plan_))
    {
        inputs.assign(inputs_.begin(), inputs_.end());
        variable_order.assign(variable_order_.begin(), variable_order_.end());
        output_order.assign(output_order_.begin(), output_order_.end());
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"inputs", &data::inputs>,
                           urd::field<"variable_order", &data::variable_order>,
                           urd::field<"output_order", &data::output_order>,
                           urd::field<"plan", &data::plan>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::inputs, &data::variable_order, &data::output_order> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::relational::Query<runir::kr::relational::QueryGenericJoinTag>> key() const noexcept
    { return urd::key<runir::kr::relational::Query<runir::kr::relational::QueryGenericJoinTag>>(index); }
};
}  // namespace urd

#endif
