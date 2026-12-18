// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_FEATURE_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_FEATURE_DATA_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/syntax/feature_data.hpp"

#include <boost/mp11.hpp>
#include <cista/containers/string.h>
#include <concepts>
#include <string>
#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace runir::kr::description_logic::outputs
{

/// The DL records a DL feature of Category (Relation) is: a concept (arity 1) or a role (arity 2).
template<runir::kr::features::FeatureTag Category>
struct FeatureExpression
{
    using Types = boost::mp11::mp_list<runir::kr::description_logic::Constructor<runir::kr::description_logic::ConceptTag>,
                                       runir::kr::description_logic::Constructor<runir::kr::description_logic::RoleTag>>;
};

}  // namespace runir::kr::description_logic::outputs

namespace urd
{

template<runir::kr::features::FeatureTag Category>
struct data<runir::kr::description_logic::outputs::ConcreteFeature<Category>>
{
    urd::key<runir::kr::description_logic::outputs::ConcreteFeature<Category>> index;
    urd::index_variant<typename runir::kr::description_logic::outputs::FeatureExpression<Category>::Types> expression;

    data() = default;

    explicit data(urd::index_variant<typename runir::kr::description_logic::outputs::FeatureExpression<Category>::Types> expression_) :
        index(),
        expression(std::move(expression_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &data::expression>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::outputs::ConcreteFeature<Category>> key() const noexcept
    { return urd::key<runir::kr::description_logic::outputs::ConcreteFeature<Category>>(index); }
};

}  // namespace urd

#endif
