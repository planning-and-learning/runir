// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_ADAPTORS_SYNTAX_FEATURE_DATA_HPP_
#define RUNIR_KR_INDEXICALS_ADAPTORS_SYNTAX_FEATURE_DATA_HPP_

#include "runir/kr/indexicals/adaptors/declarations.hpp"

#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace runir::kr::indexicals::adaptors
{

/// The register or call argument an indexical feature of Category refers to.
template<runir::kr::features::FeatureTag Category>
using Reference = urd::index_variant<FeatureReferenceTypes<Category>>;

}  // namespace runir::kr::indexicals::adaptors

namespace urd
{

template<runir::kr::features::FeatureTag Category>
struct data<runir::kr::indexicals::adaptors::ConcreteFeature<Category>>
{
    urd::key<runir::kr::indexicals::adaptors::ConcreteFeature<Category>> index;
    runir::kr::indexicals::adaptors::Reference<Category> reference;

    data() = default;

    explicit data(runir::kr::indexicals::adaptors::Reference<Category> reference_) : index(), reference(std::move(reference_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"reference", &data::reference>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::indexicals::adaptors::ConcreteFeature<Category>> key() const noexcept
    { return urd::key<runir::kr::indexicals::adaptors::ConcreteFeature<Category>>(index); }
};

}  // namespace urd

#endif
