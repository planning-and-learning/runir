// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONSTRUCTION_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CONSTRUCTION_HPP_

#include "runir/kr/description_logic/syntax/constructor_data.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"

#include <concepts>
#include <variant>

namespace runir::kr::description_logic::detail
{

// infer_is_static: one overload per record shape (as data<> and view_mixin<>). Static means constant for a fixed task,
// including its goal and object universe; an operand's staticness is stored on it (interned before its parent), an
// input is static as its bound feature.

template<typename F, NullaryConceptTag Tag, typename C>
bool infer_is_static(urd::index_view<Concept<F, Tag>, C>)
{ return true; }

template<typename F, typename K, typename C>
bool infer_is_static(urd::index_view<Concept<F, AtomicStateTag<K>>, C>)
{ return std::same_as<K, tyr::formalism::StaticTag>; }

template<typename F, typename K, typename C>
bool infer_is_static(urd::index_view<Concept<F, AtomicGoalTag<K>>, C>)
{ return true; }

template<typename F, ConceptBinaryTag Tag, typename C>
bool infer_is_static(urd::index_view<Concept<F, Tag>, C> constructor)
{ return constructor.left_operand().is_static() && constructor.right_operand().is_static(); }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Concept<F, NegationTag>, C> constructor)
{ return constructor.operand().is_static(); }

template<typename F, QuantificationTag Tag, typename C>
bool infer_is_static(urd::index_view<Concept<F, Tag>, C> constructor)
{ return constructor.role().is_static() && constructor.qualifier().is_static(); }

template<typename F, NumberRestrictionTag Tag, typename C>
bool infer_is_static(urd::index_view<Concept<F, Tag>, C> constructor)
{ return constructor.role().is_static(); }

template<typename F, QualifiedNumberRestrictionTag Tag, typename C>
bool infer_is_static(urd::index_view<Concept<F, Tag>, C> constructor)
{ return constructor.role().is_static() && constructor.qualifier().is_static(); }

template<typename F, RoleComparisonTag Tag, typename C>
bool infer_is_static(urd::index_view<Concept<F, Tag>, C> constructor)
{ return constructor.left_operand().is_static() && constructor.right_operand().is_static(); }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Concept<F, RoleFillersTag>, C> constructor)
{ return constructor.role().is_static(); }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Concept<F, OneOfTag>, C>)
{ return true; }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Concept<F, NominalTag>, C>)
{ return true; }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Concept<F, InputTag>, C> constructor)
{ return constructor.input().feature().is_static(); }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Role<F, UniversalTag>, C>)
{ return true; }

template<typename F, typename K, typename C>
bool infer_is_static(urd::index_view<Role<F, AtomicStateTag<K>>, C>)
{ return std::same_as<K, tyr::formalism::StaticTag>; }

template<typename F, typename K, typename C>
bool infer_is_static(urd::index_view<Role<F, AtomicGoalTag<K>>, C>)
{ return true; }

template<typename F, RoleBinaryTag Tag, typename C>
bool infer_is_static(urd::index_view<Role<F, Tag>, C> constructor)
{ return constructor.left_operand().is_static() && constructor.right_operand().is_static(); }

template<typename F, RoleUnaryTag Tag, typename C>
bool infer_is_static(urd::index_view<Role<F, Tag>, C> constructor)
{ return constructor.operand().is_static(); }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Role<F, RestrictionTag>, C> constructor)
{ return constructor.role().is_static() && constructor.qualifier().is_static(); }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Role<F, IdentityTag>, C> constructor)
{ return constructor.operand().is_static(); }

template<typename F, typename C>
bool infer_is_static(urd::index_view<Role<F, InputTag>, C> constructor)
{ return constructor.input().feature().is_static(); }

/// Records without derived metadata are inserted as they are.
template<typename T, typename Repository>
void prepare_for_insert(const Repository&, urd::data<T>&)
{
}

template<CategoryTag Category, typename Repository>
void prepare_for_insert(const Repository& repository, urd::data<Constructor<Category>>& data)
{
    data.is_static = std::visit([&](auto index) { return infer_is_static(repository.view(index)); }, data.variant);
}

}  // namespace runir::kr::description_logic::detail

#endif
