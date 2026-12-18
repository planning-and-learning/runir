// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_DETAIL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_EVALUATION_DETAIL_HPP_

/// Building blocks of the evaluator definitions, shared with the incremental evaluators.

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/description_logic/semantics/relations.hpp"

#include <algorithm>
#include <cassert>
#include <concepts>
#include <limits>
#include <runir/kr/relational/semantics/distance.hpp>
#include <runir/kr/relational/semantics/operations.hpp>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/conjunctive_condition_view.hpp>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/states/state_builder.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <urd/elements/copy.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/slots/slots.hpp>
#include <urd/store.hpp>
#include <utility>
#include <yggdrasil/core/config.hpp>
#include <yggdrasil/formalism/copy.hpp>

namespace runir::kr::description_logic::semantics::detail
{

template<tyr::formalism::FactKind T>
auto object_index(tyr::formalism::AtomView<::tyr::GroundTag, T> atom, size_t position) -> Object
{ return atom.row().template get<Object>(position); }

/// The members a state's (or the goal's) atoms of a predicate give a concept or role, added to `result`.
template<ConceptOrRoleTag Category, typename Atoms>
void insert_atoms(Atoms&& atoms, ygg::FreeScratchRelation& result)
{
    for (const auto atom : atoms)
    {
        if constexpr (std::same_as<Category, ConceptTag>)
            insert(result, object_index(atom, 0));
        else
            insert(result, std::pair(object_index(atom, 0), object_index(atom, 1)));
    }
}

/// Whether `count` satisfies a number restriction's threshold.
template<typename Tag>
bool satisfies(std::size_t count, ygg::uint_t threshold)
{
    if constexpr (std::same_as<Tag, AtLeastNumberRestrictionTag> || std::same_as<Tag, QualifiedAtLeastNumberRestrictionTag>)
        return count >= threshold;
    else if constexpr (std::same_as<Tag, AtMostNumberRestrictionTag> || std::same_as<Tag, QualifiedAtMostNumberRestrictionTag>)
        return count <= threshold;
    else
    {
        static_assert(std::same_as<Tag, ExactNumberRestrictionTag> || std::same_as<Tag, QualifiedExactNumberRestrictionTag>);
        return count == threshold;
    }
}

/// Whether every target of `source` in `lhs` is one in `rhs` (equal: and as many).
template<ygg::RelationViewConcept<ygg::Schema> L, ygg::RelationViewConcept<ygg::Schema> R>
bool successors_included(const L& lhs, const R& rhs, Object source, bool equal)
{
    auto included = true;
    for_each_successor(lhs, source, [&](Object target) { included = included && contains(rhs, source, target); });
    return included && (!equal || count_successors(lhs, source) == count_successors(rhs, source));
}

}  // namespace runir::kr::description_logic::semantics::detail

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

/// A concept constructor's denotation, written into `out`: from the state and its operands' denotations, read by
/// `operand(constructor)`.
template<tyr::TaskKind Kind, typename Tag, typename C, std::invocable<ConstructorView<ConceptTag>> Operand>
    requires BaseConceptConstructorTag<Tag>
void denote(urd::index_view<Concept<SemanticFamily, Tag>, C> constructor,
            const tyr::planning::SharedStateBuilderView<Kind>& state,
            ygg::FreeScratchRelation& out,
            Operand&& operand)
{
    [[maybe_unused]] const auto num_objects = static_cast<ygg::uint_t>(state.context().task()->task().num_objects());
    const auto each_object = [&](auto&& f)
    {
        for (ygg::uint_t object = 0; object < num_objects; ++object)
            f(Object(object));
    };

    if constexpr (std::same_as<Tag, BotTag>) {}
    else if constexpr (std::same_as<Tag, TopTag>)
        each_object([&](Object object) { insert(out, object); });
    else if constexpr (is_atomic_state_tag_v<Tag>)
        detail::insert_atoms<ConceptTag>(state.atoms(constructor.predicate()), out);
    else if constexpr (is_atomic_goal_tag_v<Tag>)
        detail::insert_atoms<ConceptTag>(
            state.context().task()->task().goal().template atoms<typename Tag::FactKind>(constructor.polarity(), constructor.predicate()),
            out);
    else if constexpr (std::same_as<Tag, IntersectionTag>)
    {
        const auto lhs = operand(constructor.left_operand());
        const auto rhs = operand(constructor.right_operand());
        for_each_member<ConceptTag>(lhs,
                                    [&](Object object)
                                    {
                                        if (contains(rhs, object))
                                            insert(out, object);
                                    });
    }
    else if constexpr (std::same_as<Tag, UnionTag>)
    {
        const auto lhs = operand(constructor.left_operand());
        const auto rhs = operand(constructor.right_operand());
        for_each_member<ConceptTag>(lhs, [&](Object object) { insert(out, object); });
        for_each_member<ConceptTag>(rhs, [&](Object object) { insert(out, object); });
    }
    else if constexpr (std::same_as<Tag, NegationTag>)
    {
        const auto arg = operand(constructor.operand());
        each_object(
            [&](Object object)
            {
                if (!contains(arg, object))
                    insert(out, object);
            });
    }
    else if constexpr (std::same_as<Tag, ValueRestrictionTag> || std::same_as<Tag, ExistentialQuantificationTag>)
    {
        const auto role = operand(constructor.role());
        const auto qualifier = operand(constructor.qualifier());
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
        const auto role = operand(constructor.role());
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
        const auto role = operand(constructor.role());
        const auto qualifier = operand(constructor.qualifier());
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
        const auto lhs = operand(constructor.left_operand());
        const auto rhs = operand(constructor.right_operand());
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
        const auto role = operand(constructor.role());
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
        static_assert(false, "unhandled DL concept constructor tag in denote");
    }
}

/// A role constructor's denotation, written into `out`: from the state and its operands' denotations, read by
/// `operand(constructor)`.
template<tyr::TaskKind Kind, typename Tag, typename C, std::invocable<ConstructorView<RoleTag>> Operand>
    requires BaseRoleConstructorTag<Tag>
void denote(urd::index_view<Role<SemanticFamily, Tag>, C> constructor,
            const tyr::planning::SharedStateBuilderView<Kind>& state,
            ygg::FreeScratchRelation& out,
            Operand&& operand)
{
    [[maybe_unused]] const auto num_objects = static_cast<ygg::uint_t>(state.context().task()->task().num_objects());

    if constexpr (std::same_as<Tag, UniversalTag>)
    {
        for (ygg::uint_t source = 0; source < num_objects; ++source)
            for (ygg::uint_t target = 0; target < num_objects; ++target)
                insert(out, std::pair(Object(source), Object(target)));
    }
    else if constexpr (is_atomic_state_tag_v<Tag>)
        detail::insert_atoms<RoleTag>(state.atoms(constructor.predicate()), out);
    else if constexpr (is_atomic_goal_tag_v<Tag>)
        detail::insert_atoms<RoleTag>(
            state.context().task()->task().goal().template atoms<typename Tag::FactKind>(constructor.polarity(), constructor.predicate()),
            out);
    else if constexpr (std::same_as<Tag, IntersectionTag>)
    {
        const auto lhs = operand(constructor.left_operand());
        const auto rhs = operand(constructor.right_operand());
        for_each_member<RoleTag>(lhs,
                                 [&](const auto& pair)
                                 {
                                     if (contains(rhs, pair))
                                         insert(out, pair);
                                 });
    }
    else if constexpr (std::same_as<Tag, UnionTag>)
    {
        const auto lhs = operand(constructor.left_operand());
        const auto rhs = operand(constructor.right_operand());
        for_each_member<RoleTag>(lhs, [&](const auto& pair) { insert(out, pair); });
        for_each_member<RoleTag>(rhs, [&](const auto& pair) { insert(out, pair); });
    }
    else if constexpr (std::same_as<Tag, ComplementTag>)
    {
        const auto arg = operand(constructor.operand());
        for (ygg::uint_t source = 0; source < num_objects; ++source)
            for (ygg::uint_t target = 0; target < num_objects; ++target)
                if (!contains(arg, Object(source), Object(target)))
                    insert(out, std::pair(Object(source), Object(target)));
    }
    else if constexpr (std::same_as<Tag, InverseTag>)
    {
        const auto arg = operand(constructor.operand());
        for_each_member<RoleTag>(arg, [&](const auto& pair) { insert(out, std::pair(pair.second, pair.first)); });
    }
    else if constexpr (std::same_as<Tag, CompositionTag>)
    {
        const auto lhs = operand(constructor.left_operand());
        const auto rhs = operand(constructor.right_operand());
        for_each_member<RoleTag>(lhs,
                                 [&](const auto& pair)
                                 { for_each_successor(rhs, pair.second, [&](Object target) { insert(out, std::pair(pair.first, target)); }); });
    }
    else if constexpr (std::same_as<Tag, TransitiveClosureTag> || std::same_as<Tag, ReflexiveTransitiveClosureTag>)
    {
        const auto arg = operand(constructor.operand());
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
        const auto role = operand(constructor.role());
        const auto qualifier = operand(constructor.qualifier());
        for_each_member<RoleTag>(role,
                                 [&](const auto& pair)
                                 {
                                     if (contains(qualifier, pair.second))
                                         insert(out, pair);
                                 });
    }
    else if constexpr (std::same_as<Tag, IdentityTag>)
    {
        const auto arg = operand(constructor.operand());
        for_each_member<ConceptTag>(arg, [&](Object object) { insert(out, std::pair(object, object)); });
    }
    else
    {
        static_assert(false, "unhandled DL role constructor tag in denote");
    }
}

/// An input is never denoted: its unit reads its bound feature's value, static or not.
template<tyr::TaskKind Kind, typename C, std::invocable<ConstructorView<ConceptTag>> Operand>
void denote(urd::index_view<Concept<SemanticFamily, InputTag>, C>, const tyr::planning::SharedStateBuilderView<Kind>&, ygg::FreeScratchRelation&, Operand&&)
{ throw std::logic_error("DL evaluation: an input is denoted by its bound feature."); }

template<tyr::TaskKind Kind, typename C, std::invocable<ConstructorView<RoleTag>> Operand>
void denote(urd::index_view<Role<SemanticFamily, InputTag>, C>, const tyr::planning::SharedStateBuilderView<Kind>&, ygg::FreeScratchRelation&, Operand&&)
{ throw std::logic_error("DL evaluation: an input is denoted by its bound feature."); }

/// A constructor's denotation, written into `out`.
template<tyr::TaskKind Kind, CategoryTag Category, std::invocable<ConstructorView<Category>> Operand>
void denote(ConstructorView<Category> constructor, const tyr::planning::SharedStateBuilderView<Kind>& state, ygg::FreeScratchRelation& out, Operand&& operand)
{ std::visit([&](auto concrete) { denote<Kind>(concrete, state, out, operand); }, constructor.variant()); }

}  // namespace runir::kr::description_logic::semantics

#endif
