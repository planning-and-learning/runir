// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_IMPL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_IMPL_HPP_

#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/evaluation_decl.hpp"
#include "runir/kr/description_logic/semantics/evaluation_storage.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"

#include <urd/elements/copy.hpp>

namespace runir::kr::description_logic::semantics
{

namespace detail
{
/// The targets reached from `source` in a role's relation by one or more steps, into `reached` (one flag per object)
/// and appended to `order`.
template<ygg::RelationViewConcept<ygg::Schema> R>
void reach(const R& role, Object source, urd::Store<urd::sequence<bool>>& reached, urd::Store<urd::sequence<Object>>& order)
{
    const auto first = order.size();
    for_each_successor(role,
                       source,
                       [&](Object target)
                       {
                           if (!reached[target.value])
                           {
                               reached[target.value] = true;
                               order.push_back(target);
                           }
                       });
    for (auto next = first; next < order.size(); ++next)
        for_each_successor(role,
                           order[next],
                           [&](Object target)
                           {
                               if (!reached[target.value])
                               {
                                   reached[target.value] = true;
                                   order.push_back(target);
                               }
                           });
}
}  // namespace detail

template<tyr::TaskKind Kind, typename Tag, StateEvaluationContextConcept<Kind> Context, typename C>
    requires ConceptConstructorTag<Tag>
auto evaluate_impl(urd::index_view<Concept<SemanticFamily, Tag>, C> constructor, Context& context) -> urd::handle<ygg::FreeScratchRelation>
{
    [[maybe_unused]] auto children = context.child_context();
    [[maybe_unused]] const auto num_objects = detail::num_objects<Kind>(context);
    auto result = draw<ConceptTag>(context.caches().scratch());
    auto& out = *result;
    const auto each_object = [&](auto&& f)
    {
        for (ygg::uint_t object = 0; object < num_objects; ++object)
            f(Object(object));
    };

    if constexpr (std::same_as<Tag, BotTag>) {}
    else if constexpr (std::same_as<Tag, TopTag>)
        each_object([&](Object object) { insert(out, object); });
    else if constexpr (is_atomic_state_tag_v<Tag>)
        detail::insert_atoms<ConceptTag>(context.state().atoms(constructor.predicate()), out);
    else if constexpr (is_atomic_goal_tag_v<Tag>)
        detail::insert_atoms<ConceptTag>(
            context.state().context().task()->task().goal().template atoms<typename Tag::FactKind>(constructor.polarity(), constructor.predicate()),
            out);
    else if constexpr (std::same_as<Tag, IntersectionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);
        for_each_member<ConceptTag>(lhs,
                                    [&](Object object)
                                    {
                                        if (contains(rhs, object))
                                            insert(out, object);
                                    });
    }
    else if constexpr (std::same_as<Tag, UnionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);
        for_each_member<ConceptTag>(lhs, [&](Object object) { insert(out, object); });
        for_each_member<ConceptTag>(rhs, [&](Object object) { insert(out, object); });
    }
    else if constexpr (std::same_as<Tag, NegationTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);
        each_object(
            [&](Object object)
            {
                if (!contains(arg, object))
                    insert(out, object);
            });
    }
    else if constexpr (std::same_as<Tag, ValueRestrictionTag> || std::same_as<Tag, ExistentialQuantificationTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        const auto qualifier = evaluate<Kind>(constructor.qualifier(), children);
        each_object(
            [&](Object source)
            {
                auto all = true;
                auto some = false;
                for_each_successor(role,
                                   source,
                                   [&](Object target)
                                   {
                                       const auto in = contains(qualifier, target);
                                       all = all && in;
                                       some = some || in;
                                   });
                if (std::same_as<Tag, ValueRestrictionTag> ? all : some)
                    insert(out, source);
            });
    }
    else if constexpr (std::same_as<Tag, AtLeastNumberRestrictionTag> || std::same_as<Tag, AtMostNumberRestrictionTag>
                       || std::same_as<Tag, ExactNumberRestrictionTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        each_object(
            [&](Object source)
            {
                if (detail::satisfies<Tag>(count_successors(role, source), constructor.n()))
                    insert(out, source);
            });
    }
    else if constexpr (std::same_as<Tag, QualifiedAtLeastNumberRestrictionTag> || std::same_as<Tag, QualifiedAtMostNumberRestrictionTag>
                       || std::same_as<Tag, QualifiedExactNumberRestrictionTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        const auto qualifier = evaluate<Kind>(constructor.qualifier(), children);
        each_object(
            [&](Object source)
            {
                auto count = std::size_t { 0 };
                for_each_successor(role, source, [&](Object target) { count += contains(qualifier, target) ? 1 : 0; });
                if (detail::satisfies<Tag>(count, constructor.n()))
                    insert(out, source);
            });
    }
    else if constexpr (std::same_as<Tag, RoleValueMapTag> || std::same_as<Tag, AgreementTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);
        each_object(
            [&](Object source)
            {
                if (detail::successors_included(lhs, rhs, source, std::same_as<Tag, AgreementTag>))
                    insert(out, source);
            });
    }
    else if constexpr (std::same_as<Tag, NominalTag>)
    {
        assert(ygg::uint_t(constructor.object().index().value) < num_objects);
        insert(out, constructor.object().index());
    }
    else if constexpr (std::same_as<Tag, RoleFillersTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        each_object(
            [&](Object source)
            {
                auto all = true;
                for (const auto filler : constructor.objects())
                    all = all && contains(role, source, filler.index());
                if (all)
                    insert(out, source);
            });
    }
    else if constexpr (std::same_as<Tag, OneOfTag>)
    {
        for (const auto object : constructor.objects())
            insert(out, object.index());
    }
    else
    {
        static_assert(false, "unhandled DL concept constructor tag in evaluate_impl");
    }

    return result;
}

template<tyr::TaskKind Kind, typename Tag, StateEvaluationContextConcept<Kind> Context, typename C>
    requires RoleConstructorTag<Tag>
auto evaluate_impl(urd::index_view<Role<SemanticFamily, Tag>, C> constructor, Context& context) -> urd::handle<ygg::FreeScratchRelation>
{
    [[maybe_unused]] auto children = context.child_context();
    [[maybe_unused]] const auto num_objects = detail::num_objects<Kind>(context);
    auto result = draw<RoleTag>(context.caches().scratch());
    auto& out = *result;

    if constexpr (std::same_as<Tag, UniversalTag>)
    {
        for (ygg::uint_t source = 0; source < num_objects; ++source)
            for (ygg::uint_t target = 0; target < num_objects; ++target)
                insert(out, std::pair(Object(source), Object(target)));
    }
    else if constexpr (is_atomic_state_tag_v<Tag>)
        detail::insert_atoms<RoleTag>(context.state().atoms(constructor.predicate()), out);
    else if constexpr (is_atomic_goal_tag_v<Tag>)
        detail::insert_atoms<RoleTag>(
            context.state().context().task()->task().goal().template atoms<typename Tag::FactKind>(constructor.polarity(), constructor.predicate()),
            out);
    else if constexpr (std::same_as<Tag, IntersectionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);
        for_each_member<RoleTag>(lhs,
                                 [&](const auto& pair)
                                 {
                                     if (contains(rhs, pair))
                                         insert(out, pair);
                                 });
    }
    else if constexpr (std::same_as<Tag, UnionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);
        for_each_member<RoleTag>(lhs, [&](const auto& pair) { insert(out, pair); });
        for_each_member<RoleTag>(rhs, [&](const auto& pair) { insert(out, pair); });
    }
    else if constexpr (std::same_as<Tag, ComplementTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);
        for (ygg::uint_t source = 0; source < num_objects; ++source)
            for (ygg::uint_t target = 0; target < num_objects; ++target)
                if (!contains(arg, Object(source), Object(target)))
                    insert(out, std::pair(Object(source), Object(target)));
    }
    else if constexpr (std::same_as<Tag, InverseTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);
        for_each_member<RoleTag>(arg, [&](const auto& pair) { insert(out, std::pair(pair.second, pair.first)); });
    }
    else if constexpr (std::same_as<Tag, CompositionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);
        for_each_member<RoleTag>(lhs,
                                 [&](const auto& pair)
                                 { for_each_successor(rhs, pair.second, [&](Object target) { insert(out, std::pair(pair.first, target)); }); });
    }
    else if constexpr (std::same_as<Tag, TransitiveClosureTag> || std::same_as<Tag, ReflexiveTransitiveClosureTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);
        // ponytail: a search per source, O(n·|R|); reuse closed rows (Tarjan, as the incremental graph) if it shows.
        auto reached = urd::Store<urd::sequence<bool>>();
        auto order = urd::Store<urd::sequence<Object>>();
        for (ygg::uint_t source = 0; source < num_objects; ++source)
        {
            reached.assign(num_objects, false);
            order.clear();
            if constexpr (std::same_as<Tag, ReflexiveTransitiveClosureTag>)
            {
                reached[source] = true;
                order.push_back(Object(source));
            }
            detail::reach(arg, Object(source), reached, order);
            for (const auto target : order)
                insert(out, std::pair(Object(source), target));
        }
    }
    else if constexpr (std::same_as<Tag, RestrictionTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        const auto qualifier = evaluate<Kind>(constructor.qualifier(), children);
        for_each_member<RoleTag>(role,
                                 [&](const auto& pair)
                                 {
                                     if (contains(qualifier, pair.second))
                                         insert(out, pair);
                                 });
    }
    else if constexpr (std::same_as<Tag, IdentityTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);
        for_each_member<ConceptTag>(arg, [&](Object object) { insert(out, std::pair(object, object)); });
    }
    else
    {
        static_assert(false, "unhandled DL role constructor tag in evaluate_impl");
    }

    return result;
}

template<tyr::TaskKind Kind, CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate_impl(ConstructorView<Category> constructor, Context& context) -> urd::handle<ygg::FreeScratchRelation>
{
    return std::visit([&](auto child) { return evaluate_impl<Kind>(child, context); }, constructor.variant());
}

template<tyr::TaskKind Kind, CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate(ConstructorView<Category> constructor, Context& context) -> ygg::FreeRelationBuilderView
{
    const auto is_static = constructor.is_static();
    auto& caches = context.caches();
    if (const auto cached = caches.find(is_static, constructor))
        return *cached;
    return caches.insert(is_static, constructor, evaluate_impl<Kind>(constructor, context));
}

/// An input: the value of the feature bound to it.
template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context, typename C>
auto evaluate_impl(urd::index_view<Concept<SemanticFamily, InputTag>, C> constructor, Context& context) -> urd::handle<ygg::FreeScratchRelation>
{ return detail::input_denotation<Kind, ConceptTag>(constructor.input().identifier(), context); }

template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context, typename C>
auto evaluate_impl(urd::index_view<Role<SemanticFamily, InputTag>, C> constructor, Context& context) -> urd::handle<ygg::FreeScratchRelation>
{ return detail::input_denotation<Kind, RoleTag>(constructor.input().identifier(), context); }

}  // namespace runir::kr::description_logic::semantics

#endif
