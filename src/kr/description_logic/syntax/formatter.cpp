// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/formatter.hpp"
#include "runir/kr/propositional/declarations.hpp"

#include "runir/kr/description_logic/syntax/cnf_grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/formatter.hpp"
#include "runir/kr/description_logic/syntax/grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/grammar/formatter.hpp"
#include "runir/kr/description_logic/syntax/record_view.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/formatter.hpp"

#include <concepts>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/format.hpp>
#include <utility>
#include <yggdrasil/formatting/cista_formatters.hpp>

// A constructor record is written as its keyword and its identifying members (in record order; not a derived field
// such as a plan), each after a space: a planning symbol (or a list of them) by its quoted name, a polarity as
// a Boolean keyword, anything else as fmt writes it (an operand as its record, a non-terminal by its name).

namespace description_logic = runir::kr::description_logic;

namespace
{

/// The keyword of a constructor record: its tag's, unless its category spells it (atomic constructors, the role
/// intersection and union). An input has none: it is written as its name.
template<description_logic::CategoryTag Category, typename Tag>
constexpr std::string_view record_keyword = Tag::keyword;
template<description_logic::CategoryTag Category>
constexpr std::string_view record_keyword<Category, description_logic::InputTag> = "";
template<tyr::formalism::FactKind T>
constexpr std::string_view record_keyword<description_logic::ConceptTag, description_logic::AtomicStateTag<T>> = description_logic::ConceptAtomicStateSyntaxTag::keyword;
template<tyr::formalism::FactKind T>
constexpr std::string_view record_keyword<description_logic::ConceptTag, description_logic::AtomicGoalTag<T>> = description_logic::ConceptAtomicGoalSyntaxTag::keyword;
template<tyr::formalism::FactKind T>
constexpr std::string_view record_keyword<description_logic::RoleTag, description_logic::AtomicStateTag<T>> = description_logic::RoleAtomicStateSyntaxTag::keyword;
template<tyr::formalism::FactKind T>
constexpr std::string_view record_keyword<description_logic::RoleTag, description_logic::AtomicGoalTag<T>> = description_logic::RoleAtomicGoalSyntaxTag::keyword;
template<>
constexpr std::string_view record_keyword<description_logic::RoleTag, description_logic::IntersectionTag> = description_logic::RoleIntersectionSyntaxTag::keyword;
template<>
constexpr std::string_view record_keyword<description_logic::RoleTag, description_logic::UnionTag> = description_logic::RoleUnionSyntaxTag::keyword;

/// Whether X is a planning symbol (a predicate or an object view), which a record writes as its quoted name.
template<typename X>
constexpr bool is_planning_symbol = false;
template<tyr::formalism::FactKind K, typename C>
constexpr bool is_planning_symbol<urd::index_view<tyr::formalism::Predicate<K>, C>> = true;
template<typename C>
constexpr bool is_planning_symbol<urd::index_view<tyr::formalism::Object, C>> = true;

/// A list of planning symbols (objects).
template<typename T>
concept SymbolList = std::ranges::range<T> && is_planning_symbol<std::remove_cvref_t<std::ranges::range_value_t<T>>>;

}  // namespace

template<typename F, typename Tag, typename C>
fmt::format_context::iterator fmt::formatter<std::pair<urd::index_view<description_logic::Concept<F, Tag>, C>, description_logic::Unparenthesized>>::format(
    const std::pair<urd::index_view<description_logic::Concept<F, Tag>, C>, description_logic::Unparenthesized>& value,
    fmt::format_context& context) const
{
    if constexpr (std::same_as<Tag, description_logic::InputTag>)
        return fmt::format_to(context.out(), "{}", value.first.input());
    auto out = fmt::format_to(context.out(), "{}", record_keyword<description_logic::ConceptTag, Tag>);
    const auto write = [&out]<typename T>(const T& component)
    {
        if constexpr (is_planning_symbol<T>)
            out = fmt::format_to(out, " {:?}", component.name().view());
        else if constexpr (std::same_as<T, bool>)
            out = fmt::format_to(out, " {}", component ? runir::kr::propositional::TrueTag::keyword : runir::kr::propositional::FalseTag::keyword);
        else if constexpr (SymbolList<T>)
            for (auto symbol : component)
                out = fmt::format_to(out, " {:?}", symbol.name().view());
        else
            out = fmt::format_to(out, " {}", component);
    };
    [&]<auto... Ms>(urd::Members<Ms...> /*members*/)
    { (write(value.first.template member<Ms>()), ...); }(urd::identifying_members_of<urd::record_of<urd::index_view<description_logic::Concept<F, Tag>, C>>>());
    return out;
}

template<typename F, typename Tag, typename C>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::Concept<F, Tag>, C>>::format(const urd::index_view<description_logic::Concept<F, Tag>, C>& value,
                                                                                              fmt::format_context& context) const
{
    // An input prints whole, as what it is bound to.
    if constexpr (std::same_as<Tag, description_logic::InputTag>)
        return fmt::format_to(context.out(), "{}", value.input());
    else
        return fmt::format_to(context.out(), "({})", std::pair { value, description_logic::Unparenthesized {} });
}

template<typename F, typename Tag, typename C>
fmt::format_context::iterator fmt::formatter<std::pair<urd::index_view<description_logic::Role<F, Tag>, C>, description_logic::Unparenthesized>>::format(
    const std::pair<urd::index_view<description_logic::Role<F, Tag>, C>, description_logic::Unparenthesized>& value,
    fmt::format_context& context) const
{
    if constexpr (std::same_as<Tag, description_logic::InputTag>)
        return fmt::format_to(context.out(), "{}", value.first.input());
    auto out = fmt::format_to(context.out(), "{}", record_keyword<description_logic::RoleTag, Tag>);
    const auto write = [&out]<typename T>(const T& component)
    {
        if constexpr (is_planning_symbol<T>)
            out = fmt::format_to(out, " {:?}", component.name().view());
        else if constexpr (std::same_as<T, bool>)
            out = fmt::format_to(out, " {}", component ? runir::kr::propositional::TrueTag::keyword : runir::kr::propositional::FalseTag::keyword);
        else if constexpr (SymbolList<T>)
            for (auto symbol : component)
                out = fmt::format_to(out, " {:?}", symbol.name().view());
        else
            out = fmt::format_to(out, " {}", component);
    };
    [&]<auto... Ms>(urd::Members<Ms...> /*members*/)
    { (write(value.first.template member<Ms>()), ...); }(urd::identifying_members_of<urd::record_of<urd::index_view<description_logic::Role<F, Tag>, C>>>());
    return out;
}

template<typename F, typename Tag, typename C>
fmt::format_context::iterator fmt::formatter<urd::index_view<description_logic::Role<F, Tag>, C>>::format(const urd::index_view<description_logic::Role<F, Tag>, C>& value,
                                                                                           fmt::format_context& context) const
{
    // An input prints whole, as what it is bound to.
    if constexpr (std::same_as<Tag, description_logic::InputTag>)
        return fmt::format_to(context.out(), "{}", value.input());
    else
        return fmt::format_to(context.out(), "({})", std::pair { value, description_logic::Unparenthesized {} });
}

// Each family's constructor tags (F::Tags<Category>: SemanticFamily every constructor tag, the grammar families the base
// constructor tags), each through the repository its family's records are viewed through.

// description_logic::SemanticFamily through description_logic::Repository.
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::BotTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::TopTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::IntersectionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::UnionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::NegationTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::ValueRestrictionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::ExistentialQuantificationTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AtLeastNumberRestrictionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AtMostNumberRestrictionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::ExactNumberRestrictionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::QualifiedAtLeastNumberRestrictionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::QualifiedAtMostNumberRestrictionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::QualifiedExactNumberRestrictionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::RoleValueMapTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::AgreementTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::RoleFillersTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::OneOfTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::NominalTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::SemanticFamily, description_logic::InputTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::UniversalTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::IntersectionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::UnionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::ComplementTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::InverseTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::CompositionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::TransitiveClosureTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::ReflexiveTransitiveClosureTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::RestrictionTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::IdentityTag>, description_logic::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::SemanticFamily, description_logic::InputTag>, description_logic::Repository>>;

// description_logic::grammar::GrammarFamily through description_logic::grammar::Repository.
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::BotTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::TopTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::IntersectionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::UnionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::NegationTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::ValueRestrictionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::ExistentialQuantificationTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtLeastNumberRestrictionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtMostNumberRestrictionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::ExactNumberRestrictionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::QualifiedAtLeastNumberRestrictionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::QualifiedAtMostNumberRestrictionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::QualifiedExactNumberRestrictionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::RoleValueMapTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AgreementTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::RoleFillersTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::OneOfTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::NominalTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::UniversalTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::IntersectionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::UnionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::ComplementTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::InverseTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::CompositionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::TransitiveClosureTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::ReflexiveTransitiveClosureTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::RestrictionTag>, description_logic::grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::IdentityTag>, description_logic::grammar::Repository>>;

// description_logic::cnf_grammar::CnfGrammarFamily through description_logic::cnf_grammar::Repository.
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::BotTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::TopTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::IntersectionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::UnionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::NegationTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ValueRestrictionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ExistentialQuantificationTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtLeastNumberRestrictionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtMostNumberRestrictionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ExactNumberRestrictionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::QualifiedAtLeastNumberRestrictionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::QualifiedAtMostNumberRestrictionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::QualifiedExactNumberRestrictionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::RoleValueMapTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AgreementTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::RoleFillersTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::OneOfTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::NominalTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::UniversalTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::IntersectionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::UnionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ComplementTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::InverseTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::CompositionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::TransitiveClosureTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ReflexiveTransitiveClosureTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::RestrictionTag>, description_logic::cnf_grammar::Repository>>;
template struct fmt::formatter<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::IdentityTag>, description_logic::cnf_grammar::Repository>>;

// A grammar rule's alternatives (grammar and cnf_grammar families).
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::BotTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::TopTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::IntersectionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::UnionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::NegationTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::ValueRestrictionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::ExistentialQuantificationTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtLeastNumberRestrictionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AtMostNumberRestrictionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::ExactNumberRestrictionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::QualifiedAtLeastNumberRestrictionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::QualifiedAtMostNumberRestrictionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::QualifiedExactNumberRestrictionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::RoleValueMapTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::AgreementTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::RoleFillersTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::OneOfTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::grammar::GrammarFamily, description_logic::NominalTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::UniversalTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::IntersectionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::UnionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::ComplementTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::InverseTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::CompositionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::TransitiveClosureTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::ReflexiveTransitiveClosureTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::RestrictionTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::grammar::GrammarFamily, description_logic::IdentityTag>, description_logic::grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::BotTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::TopTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::cnf_grammar::Repository>,
              description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::cnf_grammar::Repository>,
              description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::cnf_grammar::Repository>,
              description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::cnf_grammar::Repository>,
              description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::cnf_grammar::Repository>,
              description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::cnf_grammar::Repository>,
              description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::IntersectionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::UnionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::NegationTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ValueRestrictionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ExistentialQuantificationTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtLeastNumberRestrictionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtMostNumberRestrictionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ExactNumberRestrictionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::QualifiedAtLeastNumberRestrictionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::QualifiedAtMostNumberRestrictionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::QualifiedExactNumberRestrictionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::RoleValueMapTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AgreementTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::RoleFillersTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::OneOfTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Concept<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::NominalTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::UniversalTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::StaticTag>>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::FluentTag>>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicStateTag<tyr::formalism::DerivedTag>>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::StaticTag>>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::FluentTag>>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::AtomicGoalTag<tyr::formalism::DerivedTag>>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::IntersectionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::UnionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ComplementTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::InverseTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::CompositionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::TransitiveClosureTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<
    std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::ReflexiveTransitiveClosureTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::RestrictionTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
template struct fmt::formatter<std::pair<urd::index_view<description_logic::Role<description_logic::cnf_grammar::CnfGrammarFamily, description_logic::IdentityTag>, description_logic::cnf_grammar::Repository>, description_logic::Unparenthesized>>;
