// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_ICP_XEFFECT_DATA_HPP_
#define RUNIR_KR_PS_ICP_XEFFECT_DATA_HPP_

#include "runir/kr/ps/icp/declarations.hpp"
#include "runir/kr/ps/icp/object_reference.hpp"

#include <cista/containers/variant.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<>
struct data<runir::kr::ps::icp::XEffect>
{
    urd::key<runir::kr::ps::icp::XEffect> index;
    runir::kr::ps::icp::EffectOperation operation {};
    urd::flat_variant<runir::kr::ps::icp::ArgumentPosition, urd::index<runir::kr::dl::Register<runir::kr::dl::ConceptTag>>> object;
    urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::ConceptTag>> feature;

    data() = default;

    data(runir::kr::ps::icp::EffectOperation operation_,
         urd::flat_variant<runir::kr::ps::icp::ArgumentPosition, urd::index<runir::kr::dl::Register<runir::kr::dl::ConceptTag>>> object_,
         urd::index<runir::kr::ps::Feature<runir::kr::IcpFamilyTag, runir::kr::dl::ConceptTag>> feature_) :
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

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::operation, &data::object, &data::feature> {}; }

    static constexpr auto cista_members() noexcept { return urd::Members<&data::index, &data::operation, &data::object, &data::feature> {}; }

    [[nodiscard]] urd::key<runir::kr::ps::icp::XEffect> key() const noexcept { return urd::key<runir::kr::ps::icp::XEffect>(index); }
};

}  // namespace urd

#endif
