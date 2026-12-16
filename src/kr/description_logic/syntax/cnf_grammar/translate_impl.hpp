// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_TRANSLATE_IMPL_HPP_
#define RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_TRANSLATE_IMPL_HPP_

#include "runir/kr/description_logic/syntax/cnf_grammar/canonicalization.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/translate.hpp"
#include "runir/kr/description_logic/syntax/grammar/repository.hpp"

#include <cassert>
#include <concepts>
#include <string>
#include <tyr/formalism/repository.hpp>
#include <unordered_set>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/values/std_set.hpp>
#include <urd/store.hpp>
#include <utility>

namespace runir::kr::description_logic::cnf_grammar::detail
{

struct TranslationContext
{
    using GrammarBuilder = urd::builder<Grammar, Repository>;
    using GrammarData = urd::handle<GrammarBuilder>;

    const runir::kr::description_logic::grammar::GrammarView& source;
    Repository& repository;
    Builder builder;
    GrammarData data;
    urd::Store<urd::set<std::string>, urd::stable_refs> non_terminal_names;
    size_t next_fresh_index = 0;

    TranslationContext(const runir::kr::description_logic::grammar::GrammarView& source_, Repository& repository_) :
        source(source_),
        repository(repository_),
        builder(),
        data(runir::kr::description_logic::cnf_grammar::checkout<Grammar>(builder))
    {
        // Compare raw pointers: operator== on the shared_ptrs would complete the planning repository type.
        assert(repository.template pointer<tyr::formalism::Repository>().get() == source.context().template pointer<tyr::formalism::Repository>().get());
        data->domain = source.domain();
    }
};

template<runir::kr::description_logic::CategoryTag Category>
const char* category_prefix()
{
    if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
        return "c";
    else
    {
        static_assert(std::same_as<Category, runir::kr::description_logic::RoleTag>);
        return "r";
    }
}

template<runir::kr::description_logic::CategoryTag Category>
class Translator
{
private:
    TranslationContext* m_context;

    [[nodiscard]] auto& repository() const noexcept { return m_context->repository; }

    [[nodiscard]] auto& data() const noexcept { return *m_context->data; }

    [[nodiscard]] auto& non_terminal_names() const noexcept { return m_context->non_terminal_names; }

    [[nodiscard]] auto& next_fresh_index() const noexcept { return m_context->next_fresh_index; }

    template<typename T, typename Initialize>
    auto intern(Initialize&& initialize)
    {
        auto data = runir::kr::description_logic::cnf_grammar::checkout<T>(m_context->builder);
        std::forward<Initialize>(initialize)(*data);
        return repository().insert(*data, m_context->builder).first;
    }

    /// A constructor of Category, as a derivation rule's right-hand side holds it (a child of its concrete kind).
    using ConstructorChild = urd::child_variant<runir::kr::description_logic::RecordTypes<CnfGrammarFamily, Category>, Repository>;

    template<typename T, typename Initialize>
    ConstructorChild intern_concrete(Initialize&& initialize)
    { return urd::detail::as_member<ConstructorChild>(intern<T>(std::forward<Initialize>(initialize))); }

    template<typename T>
    auto intern_nullary()
    {
        return intern_concrete<T>([](auto&) {});
    }

    template<typename T, typename Operand>
    auto intern_unary(Operand operand)
    {
        return intern_concrete<T>([&](auto& data) { urd::assign(data.operand, operand); });
    }

    template<typename T, typename Left, typename Right>
    auto intern_binary(Left left, Right right)
    {
        return intern_concrete<T>(
            [&](auto& data)
            {
                data.left_operand = left;
                data.right_operand = right;
            });
    }

    template<typename T, typename Role, typename Qualifier>
    auto intern_qualified(Role role, Qualifier qualifier)
    {
        return intern_concrete<T>(
            [&](auto& data)
            {
                data.role = role;
                data.qualifier = qualifier;
            });
    }

    template<typename T, typename Predicate>
    auto intern_predicate(Predicate predicate)
    {
        return intern_concrete<T>([&](auto& data) { data.predicate = predicate; });
    }

    template<typename T, typename Predicate>
    auto intern_predicate(Predicate predicate, bool polarity)
    {
        return intern_concrete<T>(
            [&](auto& data)
            {
                data.predicate = predicate;
                data.polarity = polarity;
            });
    }

    template<typename T, typename Role>
    auto intern_number(ygg::uint_t n, Role role)
    {
        return intern_concrete<T>(
            [&](auto& data)
            {
                data.n = n;
                data.role = role;
            });
    }

    template<typename T, typename Role, typename Qualifier>
    auto intern_qualified_number(ygg::uint_t n, Role role, Qualifier qualifier)
    {
        return intern_concrete<T>(
            [&](auto& data)
            {
                data.n = n;
                data.role = role;
                data.qualifier = qualifier;
            });
    }

    auto make_fresh_non_terminal()
    {
        auto data = runir::kr::description_logic::cnf_grammar::checkout<NonTerminal<Category>>(m_context->builder);
        auto name = std::string {};
        while (name.empty() || non_terminal_names().contains(name))
        {
            name = category_prefix<Category>();
            name += '_';
            name += std::to_string(next_fresh_index()++);
        }

        data->name = name;
        non_terminal_names().insert(std::move(name));

        return repository().insert(*data, m_context->builder).first;
    }

    void add_derivation_rule(NonTerminalView<Category> lhs, ConstructorChild rhs)
    {
        const auto rule = intern<DerivationRule<Category>>(
            [&](auto& data)
            {
                data.lhs = lhs;
                data.rhs = std::move(rhs);
            });
        urd::append(this->data().*derivation_rules_member<Category, TranslationContext::GrammarBuilder>(), rule);
    }

    void add_substitution_rule(NonTerminalView<Category> lhs, NonTerminalView<Category> rhs)
    {
        const auto rule = intern<SubstitutionRule<Category>>(
            [&](auto& data)
            {
                data.lhs = lhs;
                data.rhs = rhs;
            });
        urd::append(this->data().*substitution_rules_member<Category, TranslationContext::GrammarBuilder>(), rule);
    }

public:
    Translator(TranslationContext& context) : m_context(&context) {}

    auto translate_non_terminal(runir::kr::description_logic::grammar::NonTerminalView<Category> source)
    {
        auto data = runir::kr::description_logic::cnf_grammar::checkout<NonTerminal<Category>>(m_context->builder);
        data->name = source.name().str();
        non_terminal_names().insert(std::string(data->name.str()));

        return repository().insert(*data, m_context->builder).first;
    }

    NonTerminalView<Category> translate_to_non_terminal(runir::kr::description_logic::grammar::ConstructorOrNonTerminalView<Category> source)
    {
        return std::visit(
            [&]<typename View>(View value)
            {
                if constexpr (std::same_as<View, runir::kr::description_logic::grammar::NonTerminalView<Category>>)
                {
                    return translate_non_terminal(value);
                }
                else
                {
                    auto constructor = translate_constructor(value);
                    const auto non_terminal = make_fresh_non_terminal();
                    add_derivation_rule(non_terminal, std::move(constructor));
                    return non_terminal;
                }
            },
            source);
    }

    ConstructorChild translate_constructor(runir::kr::description_logic::grammar::ConstructorView<Category> source)
    {
        return std::visit([&](auto value) { return translate_concrete_constructor(value); }, source);
    }

    void translate_rule(runir::kr::description_logic::grammar::DerivationRuleView<Category> source)
    {
        const auto lhs = translate_non_terminal(source.lhs());

        for (const auto symbol : source.rhs())
        {
            std::visit(
                [&]<typename View>(View value)
                {
                    if constexpr (std::same_as<View, runir::kr::description_logic::grammar::NonTerminalView<Category>>)
                    {
                        add_substitution_rule(lhs, translate_non_terminal(value));
                    }
                    else
                    {
                        add_derivation_rule(lhs, translate_constructor(value));
                    }
                },
                symbol);
        }
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::BotTag>)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    { return intern_nullary<Concept<CnfGrammarFamily, runir::kr::description_logic::BotTag>>(); }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::TopTag>)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    { return intern_nullary<Concept<CnfGrammarFamily, runir::kr::description_logic::TopTag>>(); }

    template<tyr::formalism::FactKind T>
    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::AtomicStateTag<T>> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    { return intern_predicate<Concept<CnfGrammarFamily, runir::kr::description_logic::AtomicStateTag<T>>>(source.predicate()); }

    template<tyr::formalism::FactKind T>
    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::AtomicGoalTag<T>> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    { return intern_predicate<Concept<CnfGrammarFamily, runir::kr::description_logic::AtomicGoalTag<T>>>(source.predicate(), source.polarity()); }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::IntersectionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto lhs = translate_to_non_terminal(source.left_operand());
        const auto rhs = translate_to_non_terminal(source.right_operand());
        return intern_binary<Concept<CnfGrammarFamily, runir::kr::description_logic::IntersectionTag>>(lhs, rhs);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::UnionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto lhs = translate_to_non_terminal(source.left_operand());
        const auto rhs = translate_to_non_terminal(source.right_operand());
        return intern_binary<Concept<CnfGrammarFamily, runir::kr::description_logic::UnionTag>>(lhs, rhs);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::NegationTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto arg = translate_to_non_terminal(source.operand());
        return intern_unary<Concept<CnfGrammarFamily, runir::kr::description_logic::NegationTag>>(arg);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::ValueRestrictionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        const auto qualifier = translate_to_non_terminal(source.qualifier());
        return intern_qualified<Concept<CnfGrammarFamily, runir::kr::description_logic::ValueRestrictionTag>>(role, qualifier);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::ExistentialQuantificationTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        const auto qualifier = translate_to_non_terminal(source.qualifier());
        return intern_qualified<Concept<CnfGrammarFamily, runir::kr::description_logic::ExistentialQuantificationTag>>(role, qualifier);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::AtLeastNumberRestrictionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        return intern_number<Concept<CnfGrammarFamily, runir::kr::description_logic::AtLeastNumberRestrictionTag>>(source.n(), role);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::AtMostNumberRestrictionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        return intern_number<Concept<CnfGrammarFamily, runir::kr::description_logic::AtMostNumberRestrictionTag>>(source.n(), role);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::ExactNumberRestrictionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        return intern_number<Concept<CnfGrammarFamily, runir::kr::description_logic::ExactNumberRestrictionTag>>(source.n(), role);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        const auto qualifier = translate_to_non_terminal(source.qualifier());
        return intern_qualified_number<Concept<CnfGrammarFamily, runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag>>(source.n(), role, qualifier);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        const auto qualifier = translate_to_non_terminal(source.qualifier());
        return intern_qualified_number<Concept<CnfGrammarFamily, runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag>>(source.n(), role, qualifier);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::QualifiedExactNumberRestrictionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        const auto qualifier = translate_to_non_terminal(source.qualifier());
        return intern_qualified_number<Concept<CnfGrammarFamily, runir::kr::description_logic::QualifiedExactNumberRestrictionTag>>(source.n(), role, qualifier);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::RoleValueMapTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto lhs = translate_child<runir::kr::description_logic::RoleTag>(source.left_operand());
        const auto rhs = translate_child<runir::kr::description_logic::RoleTag>(source.right_operand());
        return intern_binary<Concept<CnfGrammarFamily, runir::kr::description_logic::RoleValueMapTag>>(lhs, rhs);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::AgreementTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto lhs = translate_child<runir::kr::description_logic::RoleTag>(source.left_operand());
        const auto rhs = translate_child<runir::kr::description_logic::RoleTag>(source.right_operand());
        return intern_binary<Concept<CnfGrammarFamily, runir::kr::description_logic::AgreementTag>>(lhs, rhs);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::RoleFillersTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        const auto role = translate_child<runir::kr::description_logic::RoleTag>(source.role());
        return intern_concrete<Concept<CnfGrammarFamily, runir::kr::description_logic::RoleFillersTag>>(
            [&](auto& data)
            {
                data.role = role;
                for (const auto object : source.objects())
                    urd::append(data.objects, object);
            });
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::OneOfTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        return intern_concrete<Concept<CnfGrammarFamily, runir::kr::description_logic::OneOfTag>>(
            [&](auto& data)
            {
                for (const auto object : source.objects())
                    urd::append(data.objects, object);
            });
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::ConceptView<runir::kr::description_logic::NominalTag> source)
        requires std::same_as<Category, runir::kr::description_logic::ConceptTag>
    {
        return intern_concrete<Concept<CnfGrammarFamily, runir::kr::description_logic::NominalTag>>([&](auto& data) { data.object = source.object(); });
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::UniversalTag>)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    { return intern_nullary<Role<CnfGrammarFamily, runir::kr::description_logic::UniversalTag>>(); }

    template<tyr::formalism::FactKind T>
    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::AtomicStateTag<T>> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    { return intern_predicate<Role<CnfGrammarFamily, runir::kr::description_logic::AtomicStateTag<T>>>(source.predicate()); }

    template<tyr::formalism::FactKind T>
    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::AtomicGoalTag<T>> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    { return intern_predicate<Role<CnfGrammarFamily, runir::kr::description_logic::AtomicGoalTag<T>>>(source.predicate(), source.polarity()); }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::IntersectionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto lhs = translate_to_non_terminal(source.left_operand());
        const auto rhs = translate_to_non_terminal(source.right_operand());
        return intern_binary<Role<CnfGrammarFamily, runir::kr::description_logic::IntersectionTag>>(lhs, rhs);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::UnionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto lhs = translate_to_non_terminal(source.left_operand());
        const auto rhs = translate_to_non_terminal(source.right_operand());
        return intern_binary<Role<CnfGrammarFamily, runir::kr::description_logic::UnionTag>>(lhs, rhs);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::ComplementTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto arg = translate_to_non_terminal(source.operand());
        return intern_unary<Role<CnfGrammarFamily, runir::kr::description_logic::ComplementTag>>(arg);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::InverseTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto arg = translate_to_non_terminal(source.operand());
        return intern_unary<Role<CnfGrammarFamily, runir::kr::description_logic::InverseTag>>(arg);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::CompositionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto lhs = translate_to_non_terminal(source.left_operand());
        const auto rhs = translate_to_non_terminal(source.right_operand());
        return intern_binary<Role<CnfGrammarFamily, runir::kr::description_logic::CompositionTag>>(lhs, rhs);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::TransitiveClosureTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto arg = translate_to_non_terminal(source.operand());
        return intern_unary<Role<CnfGrammarFamily, runir::kr::description_logic::TransitiveClosureTag>>(arg);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::ReflexiveTransitiveClosureTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto arg = translate_to_non_terminal(source.operand());
        return intern_unary<Role<CnfGrammarFamily, runir::kr::description_logic::ReflexiveTransitiveClosureTag>>(arg);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::RestrictionTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto role = translate_to_non_terminal(source.role());
        const auto qualifier = translate_child<runir::kr::description_logic::ConceptTag>(source.qualifier());
        return intern_qualified<Role<CnfGrammarFamily, runir::kr::description_logic::RestrictionTag>>(role, qualifier);
    }

    auto translate_concrete_constructor(runir::kr::description_logic::grammar::RoleView<runir::kr::description_logic::IdentityTag> source)
        requires std::same_as<Category, runir::kr::description_logic::RoleTag>
    {
        const auto arg = translate_child<runir::kr::description_logic::ConceptTag>(source.operand());
        return intern_unary<Role<CnfGrammarFamily, runir::kr::description_logic::IdentityTag>>(arg);
    }

    template<runir::kr::description_logic::CategoryTag ChildCategory>
    auto translate_child(runir::kr::description_logic::grammar::ConstructorOrNonTerminalView<ChildCategory> source)
    {
        auto child_translator = Translator<ChildCategory>(*m_context);
        return child_translator.translate_to_non_terminal(source);
    }
};

template<runir::kr::description_logic::CategoryTag Category>
void translate_category(TranslationContext& context)
{
    auto translator = Translator<Category>(context);

    if (auto start = context.source.template start<Category>())
        urd::assign((*context.data).*start_member<Category, TranslationContext::GrammarBuilder>(), translator.translate_non_terminal(*start));

    for (const auto rule : context.source.template derivation_rules<Category>())
        translator.translate_rule(rule);
}

inline auto translate_impl(const runir::kr::description_logic::grammar::GrammarView& grammar, Repository& repository)
{
    auto context = TranslationContext(grammar, repository);

    translate_category<runir::kr::description_logic::ConceptTag>(context);
    translate_category<runir::kr::description_logic::RoleTag>(context);

    return repository.insert(*context.data, context.builder).first;
}

}  // namespace runir::kr::description_logic::cnf_grammar::detail

#endif
