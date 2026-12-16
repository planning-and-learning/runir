// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_XCONDITION_DATA_HPP_
#define RUNIR_KR_POLICY_SYNTAX_XCONDITION_DATA_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/syntax/object_reference.hpp"

#include <cista/containers/variant.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<>
struct data<runir::kr::policy::XCondition>
{
    urd::key<runir::kr::policy::XCondition> index;
    runir::kr::policy::ConditionOperation operation {};
    urd::flat_variant<runir::kr::policy::ArgumentPosition, urd::index<runir::kr::indexicals::Register<runir::kr::description_logic::ConceptTag>>> object;
    urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>> feature;

    data() = default;

    data(runir::kr::policy::ConditionOperation operation_,
         urd::flat_variant<runir::kr::policy::ArgumentPosition, urd::index<runir::kr::indexicals::Register<runir::kr::description_logic::ConceptTag>>> object_,
         urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>> feature_) :
        index(),
        operation(operation_),
        object(std::move(object_)),
        feature(feature_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operation", &data::operation>, urd::field<"object", &data::object>, urd::field<"feature", &data::feature>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::XCondition> key() const noexcept { return urd::key<runir::kr::policy::XCondition>(index); }
};

}  // namespace urd

#endif
