// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_GENERATOR_HPP_
#define RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_GENERATOR_HPP_

#include "generation_state.hpp"
#include "pruning.hpp"
#include "runir/kr/description_logic/syntax/canonicalization.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/generate.hpp"
#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"

#include <chrono>
#include <concepts>
#include <cstddef>
#include <tyr/formalism/declarations.hpp>
#include <tyr/planning/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace runir::kr::description_logic::cnf_grammar::detail
{

template<tyr::TaskKind Kind>
class Generator
{
private:
    GrammarView m_grammar;
    runir::kr::description_logic::Repository* m_output_repository;
    const GenerateOptions* m_options;
    runir::kr::description_logic::Builder m_builder;
    GenerateResultsFor m_result;
    GeneratedSentences m_sentences;
    Pruning<Kind> m_pruning;
    Timeout m_timeout;
    size_t m_complexity = 1;

    bool out_of_time()
    {
        if (!m_timeout.has_finished())
            return false;

        m_result.status = GenerateStatus::OUT_OF_TIME;
        return true;
    }

    template<runir::kr::description_logic::CategoryTag Category, typename T, typename Initialize>
    auto intern_wrapped(Initialize&& initialize)
    {
        auto data = runir::kr::description_logic::checkout<T>(m_builder);
        std::forward<Initialize>(initialize)(*data);
        const auto concrete = m_output_repository->insert(*data, m_builder).first;

        auto wrapper = runir::kr::description_logic::checkout<runir::kr::description_logic::Constructor<Category>>(m_builder);
        urd::assign(wrapper->variant, concrete);
        return m_output_repository->insert(*wrapper, m_builder).first;
    }

    template<runir::kr::description_logic::CategoryTag Category, typename T>
    auto intern_nullary()
    {
        return intern_wrapped<Category, T>([](auto&) {});
    }

    template<runir::kr::description_logic::CategoryTag Category, typename T, typename Operand>
    auto intern_unary(Operand operand)
    {
        return intern_wrapped<Category, T>([&](auto& data) { urd::assign(data.operand, m_output_repository->view(operand)); });
    }

    template<runir::kr::description_logic::CategoryTag Category, typename T, typename Left, typename Right>
    auto intern_binary(Left left, Right right)
    {
        return intern_wrapped<Category, T>(
            [&](auto& data)
            {
                data.left_operand = m_output_repository->view(left);
                data.right_operand = m_output_repository->view(right);
            });
    }

    template<runir::kr::description_logic::CategoryTag Category, typename T, typename Role, typename Qualifier>
    auto intern_qualified(Role role, Qualifier qualifier)
    {
        return intern_wrapped<Category, T>(
            [&](auto& data)
            {
                data.role = m_output_repository->view(role);
                data.qualifier = m_output_repository->view(qualifier);
            });
    }

    template<runir::kr::description_logic::CategoryTag Category, typename T, typename Predicate>
    auto intern_predicate(Predicate predicate)
    {
        return intern_wrapped<Category, T>([&](auto& data) { data.predicate = predicate; });
    }

    template<runir::kr::description_logic::CategoryTag Category, typename T, typename Predicate>
    auto intern_predicate(Predicate predicate, bool polarity)
    {
        return intern_wrapped<Category, T>(
            [&](auto& data)
            {
                data.predicate = predicate;
                data.polarity = polarity;
            });
    }

    template<runir::kr::description_logic::CategoryTag Category>
    void keep(NonTerminalView<Category> lhs, urd::index<runir::kr::description_logic::Constructor<Category>> constructor)
    { m_sentences.add(lhs, m_complexity, constructor); }

    template<runir::kr::description_logic::CategoryTag Category>
    bool maybe_keep(NonTerminalView<Category> lhs, runir::kr::description_logic::ConstructorView<Category> constructor)
    {
        ++m_result.statistics.num_generated;

        if (m_pruning.should_prune(lhs, constructor))
        {
            ++m_result.statistics.num_pruned;
            return false;
        }

        ++m_result.statistics.num_kept;
        keep(lhs, constructor.index());
        return true;
    }

    template<runir::kr::description_logic::CategoryTag Category, typename F>
    bool generate_nullary(NonTerminalView<Category> lhs, F&& make)
    {
        if (m_complexity != 1)
            return true;

        maybe_keep(lhs, std::forward<F>(make)());
        return !out_of_time();
    }

    template<runir::kr::description_logic::CategoryTag Category, typename ChildCategory, typename F>
    bool generate_unary(NonTerminalView<Category> lhs, NonTerminalView<ChildCategory> arg, F make)
    {
        if (m_complexity < 2)
            return true;

        for (auto child : m_sentences.get(arg, m_complexity - 1))
        {
            maybe_keep(lhs, make(child));
            if (out_of_time())
                return false;
        }

        return true;
    }

    template<runir::kr::description_logic::CategoryTag Category, typename LhsCategory, typename RhsCategory, typename F>
    bool
    generate_binary(NonTerminalView<Category> lhs, NonTerminalView<LhsCategory> child_lhs, NonTerminalView<RhsCategory> child_rhs, bool commutative, F make)
    {
        if (m_complexity < 3)
            return true;

        bool operands_are_interchangeable = false;
        if constexpr (std::same_as<LhsCategory, RhsCategory>)
            operands_are_interchangeable = child_lhs == child_rhs;

        for (size_t i = 1; i < m_complexity - 1; ++i)
        {
            const auto j = m_complexity - i - 1;
            if (commutative && operands_are_interchangeable && i > j)
                continue;

            for (auto lhs_constructor : m_sentences.get(child_lhs, i))
            {
                for (auto rhs_constructor : m_sentences.get(child_rhs, j))
                {
                    if constexpr (std::same_as<LhsCategory, RhsCategory>)
                        if (commutative && operands_are_interchangeable && i == j && rhs_constructor < lhs_constructor)
                            continue;

                    maybe_keep(lhs, make(lhs_constructor, rhs_constructor));
                    if (out_of_time())
                        return false;
                }
            }
        }

        return true;
    }

    template<runir::kr::description_logic::CategoryTag Category>
    bool generate_rule(DerivationRuleView<Category> rule)
    {
        return std::visit([&](auto constructor) { return generate_constructor(rule.lhs(), constructor); }, rule.rhs());
    }

    template<runir::kr::description_logic::CategoryTag Category>
    bool propagate(SubstitutionRuleView<Category> rule, bool& changed)
    {
        if (rule.lhs() == rule.rhs())
            return !out_of_time();

        const auto source = m_sentences.get(rule.rhs(), m_complexity);
        for (auto constructor : source)
        {
            auto view = m_output_repository->view(constructor);
            if (!m_pruning.should_prune(rule.lhs(), view))
            {
                keep(rule.lhs(), constructor);
                changed = true;
            }

            if (out_of_time())
                return false;
        }

        return !out_of_time();
    }

    template<tyr::formalism::FactKind T>
    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::AtomicStateTag<T>> constructor)
    {
        return generate_nullary(
            lhs,
            [&]
            {
                return intern_predicate<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::AtomicStateTag<T>>>(
                    constructor.predicate());
            });
    }

    template<tyr::formalism::FactKind T>
    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::AtomicGoalTag<T>> constructor)
    {
        return generate_nullary(
            lhs,
            [&]
            {
                return intern_predicate<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::AtomicGoalTag<T>>>(
                    constructor.predicate(),
                    constructor.polarity());
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::BotTag>)
    {
        return generate_nullary(
            lhs,
            [&] { return intern_nullary<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::BotTag>>(); });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::TopTag>)
    {
        return generate_nullary(
            lhs,
            [&] { return intern_nullary<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::TopTag>>(); });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::NominalTag> constructor)
    {
        return generate_nullary(
            lhs,
            [&]
            {
                return intern_wrapped<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::NominalTag>>(
                    [&](auto& data) { data.object = constructor.object(); });
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::IntersectionTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.left_operand(),
            constructor.right_operand(),
            true,
            [&](auto child_lhs, auto child_rhs)
            {
                return intern_binary<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::IntersectionTag>>(
                    child_lhs,
                    child_rhs);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::UnionTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.left_operand(),
            constructor.right_operand(),
            true,
            [&](auto child_lhs, auto child_rhs)
            {
                return intern_binary<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::UnionTag>>(child_lhs,
                                                                                                                                                child_rhs);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::NegationTag> constructor)
    {
        return generate_unary(
            lhs,
            constructor.operand(),
            [&](auto arg)
            { return intern_unary<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::NegationTag>>(arg); });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::ValueRestrictionTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.role(),
            constructor.qualifier(),
            false,
            [&](auto role, auto qualifier)
            {
                return intern_qualified<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::ValueRestrictionTag>>(
                    role,
                    qualifier);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::ExistentialQuantificationTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.role(),
            constructor.qualifier(),
            false,
            [&](auto role, auto qualifier)
            {
                return intern_qualified<runir::kr::description_logic::ConceptTag,
                                        runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::ExistentialQuantificationTag>>(role, qualifier);
            });
    }

    template<typename Tag>
    bool generate_number_restriction(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<Tag> constructor)
    {
        return generate_unary(lhs,
                              constructor.role(),
                              [&](auto role)
                              {
                                  return intern_wrapped<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, Tag>>(
                                      [&](auto& data)
                                      {
                                          data.n = constructor.n();
                                          data.role = m_output_repository->view(role);
                                      });
                              });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::AtLeastNumberRestrictionTag> constructor)
    { return generate_number_restriction(lhs, constructor); }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::AtMostNumberRestrictionTag> constructor)
    { return generate_number_restriction(lhs, constructor); }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::ExactNumberRestrictionTag> constructor)
    { return generate_number_restriction(lhs, constructor); }

    template<typename Tag>
    bool generate_qualified_number_restriction(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<Tag> constructor)
    {
        return generate_binary(lhs,
                               constructor.role(),
                               constructor.qualifier(),
                               false,
                               [&](auto role, auto qualifier)
                               {
                                   return intern_wrapped<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, Tag>>(
                                       [&](auto& data)
                                       {
                                           data.n = constructor.n();
                                           data.role = m_output_repository->view(role);
                                           data.qualifier = m_output_repository->view(qualifier);
                                       });
                               });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::QualifiedAtLeastNumberRestrictionTag> constructor)
    { return generate_qualified_number_restriction(lhs, constructor); }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::QualifiedAtMostNumberRestrictionTag> constructor)
    { return generate_qualified_number_restriction(lhs, constructor); }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::QualifiedExactNumberRestrictionTag> constructor)
    { return generate_qualified_number_restriction(lhs, constructor); }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::RoleValueMapTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.left_operand(),
            constructor.right_operand(),
            false,
            [&](auto child_lhs, auto child_rhs)
            {
                return intern_binary<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::RoleValueMapTag>>(
                    child_lhs,
                    child_rhs);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::AgreementTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.left_operand(),
            constructor.right_operand(),
            true,
            [&](auto child_lhs, auto child_rhs)
            {
                return intern_binary<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::AgreementTag>>(child_lhs,
                                                                                                                                                    child_rhs);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::RoleFillersTag> constructor)
    {
        return generate_unary(
            lhs,
            constructor.role(),
            [&](auto role)
            {
                return intern_wrapped<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::RoleFillersTag>>(
                    [&](auto& data)
                    {
                        data.role = m_output_repository->view(role);
                        for (const auto object : constructor.objects())
                            urd::append(data.objects, object);
                    });
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::ConceptTag> lhs, ConceptView<runir::kr::description_logic::OneOfTag> constructor)
    {
        return generate_nullary(
            lhs,
            [&]()
            {
                return intern_wrapped<runir::kr::description_logic::ConceptTag, runir::kr::description_logic::Concept<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::OneOfTag>>(
                    [&](auto& data)
                    {
                        for (const auto object : constructor.objects())
                            urd::append(data.objects, object);
                    });
            });
    }

    template<tyr::formalism::FactKind T>
    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::AtomicStateTag<T>> constructor)
    {
        return generate_nullary(
            lhs,
            [&]
            {
                return intern_predicate<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::AtomicStateTag<T>>>(
                    constructor.predicate());
            });
    }

    template<tyr::formalism::FactKind T>
    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::AtomicGoalTag<T>> constructor)
    {
        return generate_nullary(
            lhs,
            [&]
            {
                return intern_predicate<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::AtomicGoalTag<T>>>(
                    constructor.predicate(),
                    constructor.polarity());
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::UniversalTag>)
    {
        return generate_nullary(
            lhs,
            [&] { return intern_nullary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::UniversalTag>>(); });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::IntersectionTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.left_operand(),
            constructor.right_operand(),
            true,
            [&](auto child_lhs, auto child_rhs)
            {
                return intern_binary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::IntersectionTag>>(child_lhs,
                                                                                                                                                 child_rhs);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::UnionTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.left_operand(),
            constructor.right_operand(),
            true,
            [&](auto child_lhs, auto child_rhs)
            {
                return intern_binary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::UnionTag>>(child_lhs, child_rhs);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::ComplementTag> constructor)
    {
        return generate_unary(
            lhs,
            constructor.operand(),
            [&](auto arg)
            { return intern_unary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::ComplementTag>>(arg); });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::InverseTag> constructor)
    {
        return generate_unary(
            lhs,
            constructor.operand(),
            [&](auto arg) { return intern_unary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::InverseTag>>(arg); });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::CompositionTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.left_operand(),
            constructor.right_operand(),
            false,
            [&](auto child_lhs, auto child_rhs)
            {
                return intern_binary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::CompositionTag>>(child_lhs,
                                                                                                                                                child_rhs);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::TransitiveClosureTag> constructor)
    {
        return generate_unary(
            lhs,
            constructor.operand(),
            [&](auto arg)
            { return intern_unary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::TransitiveClosureTag>>(arg); });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::ReflexiveTransitiveClosureTag> constructor)
    {
        return generate_unary(
            lhs,
            constructor.operand(),
            [&](auto arg)
            {
                return intern_unary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::ReflexiveTransitiveClosureTag>>(
                    arg);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::RestrictionTag> constructor)
    {
        return generate_binary(
            lhs,
            constructor.role(),
            constructor.qualifier(),
            false,
            [&](auto role, auto qualifier)
            {
                return intern_qualified<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::RestrictionTag>>(role,
                                                                                                                                                   qualifier);
            });
    }

    bool generate_constructor(NonTerminalView<runir::kr::description_logic::RoleTag> lhs, RoleView<runir::kr::description_logic::IdentityTag> constructor)
    {
        return generate_unary(
            lhs,
            constructor.operand(),
            [&](auto arg)
            { return intern_unary<runir::kr::description_logic::RoleTag, runir::kr::description_logic::Role<runir::kr::description_logic::SemanticFamily, runir::kr::description_logic::IdentityTag>>(arg); });
    }

    template<runir::kr::description_logic::CategoryTag Category>
    bool generate_category()
    {
        for (auto rule : m_grammar.template derivation_rules<Category>())
        {
            if (!generate_rule(rule))
                return false;
        }

        // ponytail: rescan unit rules; use a worklist only if substitution-heavy grammars profile poorly.
        auto changed = true;
        while (changed)
        {
            changed = false;
            for (auto rule : m_grammar.template substitution_rules<Category>())
                if (!propagate(rule, changed))
                    return false;
        }

        return true;
    }

    template<runir::kr::description_logic::CategoryTag Category>
    void collect_start()
    {
        if (auto start = m_grammar.template start<Category>())
        {
            auto& target = m_result.template constructors<Category>();
            for (size_t complexity = 0; complexity <= m_options->max_syntactic_complexity; ++complexity)
                for (auto constructor : m_sentences.get(*start, complexity))
                    target.push_back(m_output_repository->view(constructor));
        }
    }

public:
    Generator(GrammarView grammar,
              const urd::Store<urd::sequence<tyr::planning::StateView<Kind>>>& states,
              runir::kr::description_logic::Repository& output_repository,
              runir::kr::description_logic::semantics::DenotationRepository& denotation_repository,
              const GenerateOptions& options) :
        m_grammar(grammar),
        m_output_repository(&output_repository),
        m_options(&options),
        m_builder(),
        m_result(),
        m_sentences(),
        m_pruning(states, denotation_repository),
        m_timeout(options)
    {
    }

    GenerateResultsFor run()
    {
        const auto start_time = std::chrono::steady_clock::now();

        for (; m_complexity <= m_options->max_syntactic_complexity; ++m_complexity)
        {
            if (out_of_time())
                break;

            if (!generate_category<runir::kr::description_logic::ConceptTag>())
                break;
            if (!generate_category<runir::kr::description_logic::RoleTag>())
                break;
        }

        collect_start<runir::kr::description_logic::ConceptTag>();
        collect_start<runir::kr::description_logic::RoleTag>();

        m_result.statistics.total_time = std::chrono::steady_clock::now() - start_time;
        return std::move(m_result);
    }
};

}

#endif
