// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_ADAPTORS_SYNTAX_TEXT_HPP_
#define RUNIR_KR_INDEXICALS_ADAPTORS_SYNTAX_TEXT_HPP_

#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"

#include <concepts>
#include <string>
#include <string_view>
#include <variant>

namespace runir::kr::indexicals::adaptors
{

/// The keyword an indexical feature is written with: c_register, r_register, or <c>_argument.
template<typename Reference>
constexpr std::string_view keyword()
{
    using Category = category_of_t<Reference>;
    if constexpr (is_register<Reference> && std::same_as<Category, runir::kr::description_logic::ConceptTag>)
        return runir::kr::description_logic::ConceptRegisterSyntaxTag::keyword;
    else if constexpr (is_register<Reference>)
        return runir::kr::description_logic::RoleRegisterSyntaxTag::keyword;
    else
        return runir::kr::description_logic::ArgumentSyntaxTag<Category>::keyword;
}

/// An indexical feature as written, without parentheses: its keyword and the name of its register or argument (the
/// name of the DL input it is bound to).
template<runir::kr::features::FeatureTag Category, typename C>
std::string text(urd::index_view<ConcreteFeature<Category>, C> feature)
{
    return std::visit(
        [](auto reference)
        {
            using Reference = typename decltype(reference)::value_type;
            return std::string(keyword<Reference>()) + " " + std::string(reference.name());
        },
        feature.reference());
}

}  // namespace runir::kr::indexicals::adaptors

#endif
