// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_REGISTER_VIEW_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_REGISTER_VIEW_HPP_

#include "runir/kr/indexicals/syntax/register_data.hpp"

#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::indexicals::Register, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& name() const noexcept { return self().template member<&urd::record_of<V>::name>(); }

    auto arity() const noexcept { return self().template member<&urd::record_of<V>::arity>(); }

    auto identifier() const noexcept { return self().template member<&urd::record_of<V>::identifier>(); }
};
}  // namespace urd

#endif
