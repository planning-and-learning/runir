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

#include <urd/bits.hpp>
#include <urd/elements/copy.hpp>

namespace runir::kr::description_logic::semantics
{

template<tyr::TaskKind Kind, typename Tag, StateEvaluationContextConcept<Kind> Context, typename C>
    requires ConceptConstructorTag<Tag>
auto evaluate_impl(urd::index_view<Concept<SemanticFamily, Tag>, C> constructor, Context& context) -> DenotationView<ConceptTag>
{
    [[maybe_unused]] auto children = context.child_context();
    auto& repository = context.denotation_repository();
    [[maybe_unused]] const auto num_objects = detail::num_objects<Kind>(context);
    auto result = detail::make_concept_builder<Kind>(context);
    auto result_bitset = result->get();

    if constexpr (std::same_as<Tag, BotTag>) {}
    else if constexpr (std::same_as<Tag, TopTag>)
    {
        result_bitset.set();
    }
    else if constexpr (is_atomic_state_tag_v<Tag>)
    {
        detail::evaluate_atomic_state_concept<Kind>(constructor, context, *result);
    }
    else if constexpr (is_atomic_goal_tag_v<Tag>)
    {
        detail::evaluate_atomic_goal_concept<Kind>(constructor, context, *result);
    }
    else if constexpr (std::same_as<Tag, IntersectionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);
        result_bitset.copy_from(lhs.value());
        result_bitset &= rhs.value();
    }
    else if constexpr (std::same_as<Tag, UnionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);
        result_bitset.copy_from(lhs.value());
        result_bitset |= rhs.value();
    }
    else if constexpr (std::same_as<Tag, NegationTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);
        result_bitset.copy_from(arg.value());
        result_bitset.flip();
    }
    else if constexpr (std::same_as<Tag, ValueRestrictionTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        const auto concept_denotation = evaluate<Kind>(constructor.qualifier(), children);
        const auto concept_bitset = concept_denotation.value();

        result_bitset.set();
        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            if (!role.value(urd::index<tyr::formalism::Object>(object)).is_subset_of(concept_bitset))
                result_bitset.reset(object);
        }
    }
    else if constexpr (std::same_as<Tag, ExistentialQuantificationTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        const auto concept_denotation = evaluate<Kind>(constructor.qualifier(), children);
        const auto concept_bitset = concept_denotation.value();

        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            if (role.value(urd::index<tyr::formalism::Object>(object)).intersects(concept_bitset))
                result_bitset.set(object);
        }
    }
    else if constexpr (std::same_as<Tag, AtLeastNumberRestrictionTag> || std::same_as<Tag, AtMostNumberRestrictionTag>
                       || std::same_as<Tag, ExactNumberRestrictionTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            const auto count = static_cast<ygg::uint_t>(role.value(urd::index<tyr::formalism::Object>(object)).count());
            if constexpr (std::same_as<Tag, AtLeastNumberRestrictionTag>)
            {
                if (count >= constructor.n())
                    result_bitset.set(object);
            }
            else if constexpr (std::same_as<Tag, AtMostNumberRestrictionTag>)
            {
                if (count <= constructor.n())
                    result_bitset.set(object);
            }
            else if constexpr (std::same_as<Tag, ExactNumberRestrictionTag>)
            {
                if (count == constructor.n())
                    result_bitset.set(object);
            }
        }
    }
    else if constexpr (std::same_as<Tag, QualifiedAtLeastNumberRestrictionTag> || std::same_as<Tag, QualifiedAtMostNumberRestrictionTag>
                       || std::same_as<Tag, QualifiedExactNumberRestrictionTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        const auto concept_denotation = evaluate<Kind>(constructor.qualifier(), children);
        const auto concept_bitset = concept_denotation.value();

        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            const auto count = role.value(urd::index<tyr::formalism::Object>(object)).count_intersection(concept_bitset);
            if constexpr (std::same_as<Tag, QualifiedAtLeastNumberRestrictionTag>)
            {
                if (count >= constructor.n())
                    result_bitset.set(object);
            }
            else if constexpr (std::same_as<Tag, QualifiedAtMostNumberRestrictionTag>)
            {
                if (count <= constructor.n())
                    result_bitset.set(object);
            }
            else if constexpr (std::same_as<Tag, QualifiedExactNumberRestrictionTag>)
            {
                if (count == constructor.n())
                    result_bitset.set(object);
            }
        }
    }
    else if constexpr (std::same_as<Tag, RoleValueMapTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);

        result_bitset.set();
        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            if (!lhs.value(urd::index<tyr::formalism::Object>(object)).is_subset_of(rhs.value(urd::index<tyr::formalism::Object>(object))))
                result_bitset.reset(object);
        }
    }
    else if constexpr (std::same_as<Tag, AgreementTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);

        result_bitset.set();
        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            if (lhs.value(urd::index<tyr::formalism::Object>(object)) != rhs.value(urd::index<tyr::formalism::Object>(object)))
                result_bitset.reset(object);
        }
    }
    else if constexpr (std::same_as<Tag, NominalTag>)
    {
        const auto object = constructor.object().index();
        assert(ygg::uint_t(object.value) < num_objects);
        result_bitset.set(ygg::uint_t(object.value));
    }
    else if constexpr (std::same_as<Tag, RoleFillersTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            auto row = role.value(urd::index<tyr::formalism::Object>(object));
            auto contains_all_fillers = true;
            for (auto filler : constructor.objects())
            {
                if (!row.test(ygg::uint_t(filler.index().value)))
                {
                    contains_all_fillers = false;
                    break;
                }
            }
            if (contains_all_fillers)
                result_bitset.set(object);
        }
    }
    else if constexpr (std::same_as<Tag, OneOfTag>)
    {
        for (auto object : constructor.objects())
            result_bitset.set(ygg::uint_t(object.index().value));
    }
    else
    {
        static_assert(false, "unhandled DL concept constructor tag in evaluate_impl");
    }

    return repository.insert(*result, context.builder().records()).first;
}

template<tyr::TaskKind Kind, typename Tag, StateEvaluationContextConcept<Kind> Context, typename C>
    requires RoleConstructorTag<Tag>
auto evaluate_impl(urd::index_view<Role<SemanticFamily, Tag>, C> constructor, Context& context) -> DenotationView<RoleTag>
{
    [[maybe_unused]] auto children = context.child_context();
    auto& repository = context.denotation_repository();
    [[maybe_unused]] const auto num_objects = detail::num_objects<Kind>(context);
    auto result = detail::make_role_builder<Kind>(context);

    if constexpr (std::same_as<Tag, UniversalTag>)
    {
        for (ygg::uint_t object = 0; object < num_objects; ++object)
            result->get(urd::index<tyr::formalism::Object>(object)).set();
    }
    else if constexpr (is_atomic_state_tag_v<Tag>)
    {
        detail::evaluate_atomic_state_role<Kind>(constructor, context, *result);
    }
    else if constexpr (is_atomic_goal_tag_v<Tag>)
    {
        detail::evaluate_atomic_goal_role<Kind>(constructor, context, *result);
    }
    else if constexpr (std::same_as<Tag, IntersectionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);

        auto bits = result->storage_bits();
        bits.copy_from(lhs.values().bits().storage_bits());
        bits &= rhs.values().bits().storage_bits();
    }
    else if constexpr (std::same_as<Tag, UnionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);

        auto bits = result->storage_bits();
        bits.copy_from(lhs.values().bits().storage_bits());
        bits |= rhs.values().bits().storage_bits();
    }
    else if constexpr (std::same_as<Tag, ComplementTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);

        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            auto row = result->get(urd::index<tyr::formalism::Object>(object));
            row.copy_from(arg.value(urd::index<tyr::formalism::Object>(object)));
            row.flip();
        }
    }
    else if constexpr (std::same_as<Tag, InverseTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);

        for (ygg::uint_t lhs = 0; lhs < num_objects; ++lhs)
        {
            const auto row = arg.value(urd::index<tyr::formalism::Object>(lhs));
            for (const auto rhs : urd::set_bit_indices(row))
                result->get(urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(rhs))).set(lhs);
        }
    }
    else if constexpr (std::same_as<Tag, CompositionTag>)
    {
        const auto lhs = evaluate<Kind>(constructor.left_operand(), children);
        const auto rhs = evaluate<Kind>(constructor.right_operand(), children);

        for (ygg::uint_t source = 0; source < num_objects; ++source)
        {
            auto result_row = result->get(urd::index<tyr::formalism::Object>(source));
            const auto lhs_row = lhs.value(urd::index<tyr::formalism::Object>(source));

            for (const auto mid : urd::set_bit_indices(lhs_row))
                result_row |= rhs.value(urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(mid)));
        }
    }
    else if constexpr (std::same_as<Tag, TransitiveClosureTag> || std::same_as<Tag, ReflexiveTransitiveClosureTag>)
    {
        const auto arg = evaluate<Kind>(constructor.operand(), children);

        assign(*result, arg, context.builder().records());

        for (ygg::uint_t mid = 0; mid < num_objects; ++mid)
        {
            for (ygg::uint_t source = 0; source < num_objects; ++source)
            {
                auto source_row = result->get(urd::index<tyr::formalism::Object>(source));
                if (source_row[mid])
                    source_row |= result->get(urd::index<tyr::formalism::Object>(mid));
            }
        }

        if constexpr (std::same_as<Tag, ReflexiveTransitiveClosureTag>)
            for (ygg::uint_t object = 0; object < num_objects; ++object)
                result->get(urd::index<tyr::formalism::Object>(object)).set(object);
    }
    else if constexpr (std::same_as<Tag, RestrictionTag>)
    {
        const auto role = evaluate<Kind>(constructor.role(), children);
        const auto concept_denotation = evaluate<Kind>(constructor.qualifier(), children);
        const auto concept_bitset = concept_denotation.value();

        for (ygg::uint_t object = 0; object < num_objects; ++object)
        {
            auto row = result->get(urd::index<tyr::formalism::Object>(object));
            row.copy_from(role.value(urd::index<tyr::formalism::Object>(object)));
            row &= concept_bitset;
        }
    }
    else if constexpr (std::same_as<Tag, IdentityTag>)
    {
        const auto concept_denotation = evaluate<Kind>(constructor.operand(), children);
        const auto bitset = concept_denotation.value();

        for (const auto object : urd::set_bit_indices(bitset))
            result->get(urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(object))).set(object);
    }
    else
    {
        static_assert(false, "unhandled DL role constructor tag in evaluate_impl");
    }

    return repository.insert(*result, context.builder().records()).first;
}

template<tyr::TaskKind Kind, CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate_impl(ConstructorView<Category> constructor, Context& context) -> DenotationView<Category>
{
    return std::visit([&](auto child) { return evaluate_impl<Kind>(child, context); }, constructor.variant());
}

template<tyr::TaskKind Kind, CategoryTag Category, StateEvaluationContextConcept<Kind> Context>
auto evaluate(ConstructorView<Category> constructor, Context& context) -> DenotationView<Category>
{
    const auto is_static = constructor.is_static();
    auto& caches = context.caches();
    if (const auto cached = caches.find(is_static, constructor))
        return *cached;

    auto result_context = context.for_result(is_static);
    return caches.insert(is_static, constructor, evaluate_impl<Kind>(constructor, result_context));
}

/// An input: the value of the feature bound to it, as a DL denotation.
template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context, typename C>
auto evaluate_impl(urd::index_view<Concept<SemanticFamily, InputTag>, C> constructor, Context& context) -> DenotationView<ConceptTag>
{ return detail::input_denotation<Kind, ConceptTag>(constructor.input().identifier(), context); }

template<tyr::TaskKind Kind, StateEvaluationContextConcept<Kind> Context, typename C>
auto evaluate_impl(urd::index_view<Role<SemanticFamily, InputTag>, C> constructor, Context& context) -> DenotationView<RoleTag>
{ return detail::input_denotation<Kind, RoleTag>(constructor.input().identifier(), context); }

}  // namespace runir::kr::description_logic::semantics

#endif
