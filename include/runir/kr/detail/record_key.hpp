// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DETAIL_RECORD_KEY_HPP_
#define RUNIR_KR_DETAIL_RECORD_KEY_HPP_

#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::detail
{

template<typename T, typename... Ts>
consteval size_t type_position(boost::mp11::mp_list<Ts...>) noexcept
{
    size_t position = 0;
    static_cast<void>(((std::same_as<T, Ts> ? true : (++position, false)) || ...));
    return position;
}

/// Identifies a record of any type in Types, so one map or set covers the records of all types instead of one
/// container instantiation per type.
using RecordKey = std::pair<size_t, ygg::uint_t>;

template<typename Types, typename T, typename C>
RecordKey record_key(const urd::index_view<T, C>& view) noexcept
{ return { type_position<T>(Types {}), view.index().value }; }

}  // namespace runir::kr::detail

#endif
