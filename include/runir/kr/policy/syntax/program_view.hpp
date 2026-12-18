// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_PROGRAM_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_PROGRAM_VIEW_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/syntax/module_symbol_view.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/program_data.hpp"

#include <algorithm>
#include <cstddef>
#include <fmt/base.h>
#include <optional>
#include <ranges>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::policy
{
/// The syntactic complexity of a program (defined in syntactic_complexity.hpp), declared before its view, whose
/// functions() list it.
template<typename C>
std::size_t syntactic_complexity(const urd::index_view<Program, C>& view);
}  // namespace runir::kr::policy

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::policy::Program, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto entry_mod() const noexcept { return self().template member<&urd::record_of<V>::entry_mod>(); }

    auto modules() const noexcept { return self().template member<&urd::record_of<V>::modules>(); }

    template<typename Symbol>
    auto find_module(Symbol symbol) const
    {
        using Module = decltype(entry_mod());
        for (auto module_ : modules())
            if (module_.symbol() == symbol)
                return std::optional<Module>(module_);
        return std::optional<Module>();
    }

    /// The features of a tag of all modules, each once (one interned record), in the order the modules first name them.
    template<typename FeatureTag>
    [[nodiscard]] auto features() const
    {
        using Feature = std::ranges::range_value_t<decltype(entry_mod().template features<FeatureTag>())>;
        auto result = urd::Store<urd::sequence<Feature>> {};
        for (auto module_ : modules())
            for (auto feature : module_.template features<FeatureTag>())
                if (std::ranges::none_of(result, [&](const auto& kept) { return kept.index() == feature.index(); }))
                    result.push_back(feature);
        return result;
    }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::policy::syntactic_complexity)>,
                                  urd::function<"find_module", &view_mixin::template find_module<runir::kr::policy::ModuleSymbolView>, urd::arg<"symbol">>> {};
        else
            return urd::Functions<urd::function<"find_module", &view_mixin::template find_module<runir::kr::policy::ModuleSymbolView>, urd::arg<"symbol">>> {};
    }
};
}  // namespace urd

/// A program: (:program its entry and its modules), one per line.
template<>
struct fmt::formatter<runir::kr::policy::ProgramView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ProgramView& value, fmt::format_context& context) const;
};

#endif
