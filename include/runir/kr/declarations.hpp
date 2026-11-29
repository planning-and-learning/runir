// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DECLARATIONS_HPP_
#define RUNIR_KR_DECLARATIONS_HPP_

#include <concepts>
#include <memory>
#include <tyr/declarations.hpp>

namespace runir::kr
{

struct DomainContext;
using DomainContextPtr = std::shared_ptr<DomainContext>;

template<tyr::TaskKind Kind>
struct TaskContext;

template<tyr::TaskKind Kind>
using TaskContextPtr = std::shared_ptr<TaskContext<Kind>>;

struct BaseFamilyTag
{
    static constexpr auto name = "Base";
};

struct ExtFamilyTag
{
    static constexpr auto name = "Ext";
};

struct IcpFamilyTag
{
    static constexpr auto name = "Icp";
};

struct UnsFamilyTag
{
    static constexpr auto name = "Uns";
};

template<typename T>
concept FamilyTag = std::same_as<T, BaseFamilyTag> || std::same_as<T, ExtFamilyTag> || std::same_as<T, UnsFamilyTag> || std::same_as<T, IcpFamilyTag>;

}  // namespace runir::kr

#endif
