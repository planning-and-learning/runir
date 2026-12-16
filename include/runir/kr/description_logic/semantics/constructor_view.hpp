// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SEMANTICS_CONSTRUCTOR_VIEW_HPP_
#define RUNIR_SEMANTICS_CONSTRUCTOR_VIEW_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/record_view.hpp"

#include <cstddef>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::description_logic::semantics
{
/// The syntactic complexity of a constructor of each category (defined in syntactic_complexity.cpp), declared before
/// its view, whose functions() list it. Each visits its operands, of every kind in turn, so the library compiles it once
/// instead of every file that measures one (brokkr's template rules, rule 24).
std::size_t syntactic_complexity(const runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag>& view);
std::size_t syntactic_complexity(const runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag>& view);
}  // namespace runir::kr::description_logic::semantics

namespace urd
{
template<runir::kr::description_logic::CategoryTag Category, typename V>
struct view_mixin<runir::kr::description_logic::Constructor<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto variant() const noexcept { return self().template member<&urd::record_of<V>::variant>(); }

    [[nodiscard]] bool is_static() const noexcept { return self().template member<&urd::record_of<V>::is_static>(); }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

/// A constructor of a category: the constructor record it holds. Defined in src/kr/description_logic/syntax/formatter.cpp.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::Constructor<Category>, runir::kr::description_logic::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::Constructor<Category>, runir::kr::description_logic::Repository>& value, fmt::format_context& context) const;
};

#endif
