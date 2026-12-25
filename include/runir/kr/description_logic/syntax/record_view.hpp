// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_RECORD_VIEW_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_RECORD_VIEW_HPP_

#include "runir/kr/description_logic/inputs/syntax/input_view.hpp"
#include "runir/kr/description_logic/syntax/role_data.hpp"

#include <cstddef>
#include <fmt/base.h>
#include <type_traits>
#include <tyr/formalism/object_view.hpp>
#include <tyr/formalism/predicate_view.hpp>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

/// The getters of a constructor record's views, one per field in field order. Objects and predicates resolve through
/// the planning repository, operands through the view's context.
namespace runir::kr::description_logic::semantics
{
/// The syntactic complexity of a constructor record of the semantic family (defined in syntactic_complexity.hpp),
/// declared before the records' views, whose functions() list it.
template<typename Tag, typename C>
    requires runir::kr::description_logic::ConceptConstructorTag<Tag>
std::size_t syntactic_complexity(const urd::index_view<runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, Tag>, C>& view);

template<typename Tag, typename C>
    requires runir::kr::description_logic::RoleConstructorTag<Tag>
std::size_t syntactic_complexity(const urd::index_view<runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, Tag>, C>& view);

/// Whether the view V has a syntactic complexity: the view of a constructor record of the semantic family.
template<typename V>
concept Measured = requires(const V& view) { runir::kr::description_logic::semantics::syntactic_complexity(view); };
}  // namespace runir::kr::description_logic::semantics

namespace urd
{

template<typename F, runir::kr::description_logic::NullaryConceptTag Tag, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, Tag>, V>
{
    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, runir::kr::description_logic::ConceptBinaryTag Tag, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, Tag>, V>
{
    [[nodiscard]] decltype(auto) left_operand() const noexcept { return member<&record_of<V>::left_operand>(*this); }

    [[nodiscard]] decltype(auto) right_operand() const noexcept { return member<&record_of<V>::right_operand>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NegationTag>, V>
{
    [[nodiscard]] decltype(auto) operand() const noexcept { return member<&record_of<V>::operand>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, runir::kr::description_logic::QuantificationTag Tag, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, Tag>, V>
{
    [[nodiscard]] decltype(auto) role() const noexcept { return member<&record_of<V>::role>(*this); }

    [[nodiscard]] decltype(auto) qualifier() const noexcept { return member<&record_of<V>::qualifier>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, runir::kr::description_logic::NumberRestrictionTag Tag, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, Tag>, V>
{
    [[nodiscard]] decltype(auto) n() const noexcept { return member<&record_of<V>::n>(*this); }

    [[nodiscard]] decltype(auto) role() const noexcept { return member<&record_of<V>::role>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, runir::kr::description_logic::QualifiedNumberRestrictionTag Tag, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, Tag>, V>
{
    [[nodiscard]] decltype(auto) n() const noexcept { return member<&record_of<V>::n>(*this); }

    [[nodiscard]] decltype(auto) role() const noexcept { return member<&record_of<V>::role>(*this); }

    [[nodiscard]] decltype(auto) qualifier() const noexcept { return member<&record_of<V>::qualifier>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, runir::kr::description_logic::RoleComparisonTag Tag, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, Tag>, V>
{
    [[nodiscard]] decltype(auto) left_operand() const noexcept { return member<&record_of<V>::left_operand>(*this); }

    [[nodiscard]] decltype(auto) right_operand() const noexcept { return member<&record_of<V>::right_operand>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, runir::kr::description_logic::RoleFillersTag>, V>
{
    [[nodiscard]] decltype(auto) role() const noexcept { return member<&record_of<V>::role>(*this); }

    [[nodiscard]] decltype(auto) objects() const noexcept { return member<&record_of<V>::objects>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, runir::kr::description_logic::OneOfTag>, V>
{
    [[nodiscard]] decltype(auto) objects() const noexcept { return member<&record_of<V>::objects>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, runir::kr::description_logic::NominalTag>, V>
{
    [[nodiscard]] decltype(auto) object() const noexcept { return member<&record_of<V>::object>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Concept<F, runir::kr::description_logic::InputTag>, V>
{
    [[nodiscard]] decltype(auto) input() const noexcept { return member<&record_of<V>::input>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Role<F, runir::kr::description_logic::UniversalTag>, V>
{
    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, runir::kr::description_logic::RoleBinaryTag Tag, typename V>
struct view_mixin<runir::kr::description_logic::Role<F, Tag>, V>
{
    [[nodiscard]] decltype(auto) left_operand() const noexcept { return member<&record_of<V>::left_operand>(*this); }

    [[nodiscard]] decltype(auto) right_operand() const noexcept { return member<&record_of<V>::right_operand>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, runir::kr::description_logic::RoleUnaryTag Tag, typename V>
struct view_mixin<runir::kr::description_logic::Role<F, Tag>, V>
{
    [[nodiscard]] decltype(auto) operand() const noexcept { return member<&record_of<V>::operand>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Role<F, runir::kr::description_logic::RestrictionTag>, V>
{
    [[nodiscard]] decltype(auto) role() const noexcept { return member<&record_of<V>::role>(*this); }

    [[nodiscard]] decltype(auto) qualifier() const noexcept { return member<&record_of<V>::qualifier>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Role<F, runir::kr::description_logic::IdentityTag>, V>
{
    [[nodiscard]] decltype(auto) operand() const noexcept { return member<&record_of<V>::operand>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

template<typename F, typename V>
struct view_mixin<runir::kr::description_logic::Role<F, runir::kr::description_logic::InputTag>, V>
{
    [[nodiscard]] decltype(auto) input() const noexcept { return member<&record_of<V>::input>(*this); }

    static constexpr auto functions() noexcept
    {
        if constexpr (runir::kr::description_logic::semantics::Measured<V>)
            return urd::Functions<urd::function<"syntactic_complexity",
                                                static_cast<std::size_t (*)(const V&)>(&runir::kr::description_logic::semantics::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

/// A concept constructor: (keyword components...), its identifying members in record order. Defined in src/kr/description_logic/syntax/formatter.cpp.
template<typename F, typename Tag>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::Concept<F, Tag>, runir::kr::description_logic::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::Concept<F, Tag>, runir::kr::description_logic::Repository>& value,
                                         fmt::format_context& context) const;
};

/// A role constructor: (keyword components...), its identifying members in record order. Defined in src/kr/description_logic/syntax/formatter.cpp.
template<typename F, typename Tag>
struct fmt::formatter<urd::index_view<runir::kr::description_logic::Role<F, Tag>, runir::kr::description_logic::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::description_logic::Role<F, Tag>, runir::kr::description_logic::Repository>& value,
                                         fmt::format_context& context) const;
};

#endif
