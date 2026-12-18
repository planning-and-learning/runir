// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_DECLARATIONS_HPP_
#define RUNIR_KR_ATOMS_DECLARATIONS_HPP_

#include <boost/mp11.hpp>
#include <memory>
#include <string_view>
#include <tyr/formalism/declarations.hpp>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

/// The atoms of a predicate in the state or in the goal: the relations every other language reads the state through,
/// as inputs. Its features (outputs/) are relations of the predicate's arity, columns x1 … xk.
namespace runir::kr::atoms
{

/// The atoms of a predicate in the state.
template<tyr::formalism::FactKind T>
struct AtomicStateTag
{
    static constexpr std::string_view name = urd::joined_name<"AtomicState", T::name>;
    using FactKind = T;
};

/// The atoms of a predicate in the goal, of a polarity.
template<tyr::formalism::FactKind T>
struct AtomicGoalTag
{
    static constexpr std::string_view name = urd::joined_name<"AtomicGoal", T::name>;
    using FactKind = T;
};

/// Fact kind of an atomic state or goal tag.
template<typename Tag>
using TagFactKind = typename Tag::FactKind;

template<typename T>
struct IsAtomicStateTag : std::false_type
{
};

template<tyr::formalism::FactKind T>
struct IsAtomicStateTag<AtomicStateTag<T>> : std::true_type
{
};

template<typename T>
inline constexpr bool is_atomic_state_tag_v = IsAtomicStateTag<T>::value;

/// The surface keywords: (q_atomic_state "p"), (q_atomic_goal "p" true|false).
struct AtomicStateSyntaxTag
{
    static constexpr auto keyword = "q_atomic_state";
};

struct AtomicGoalSyntaxTag
{
    static constexpr auto keyword = "q_atomic_goal";
};

/// The atoms of a predicate, in the state (AtomicStateTag) or the goal (AtomicGoalTag).
template<typename Tag>
struct Atom
{
    static constexpr std::string_view name = urd::joined_name<"Atoms", Tag::name>;
    using storage = urd::interned;
};

using AtomTypes = boost::mp11::mp_list<Atom<AtomicStateTag<tyr::formalism::StaticTag>>,
                                       Atom<AtomicStateTag<tyr::formalism::FluentTag>>,
                                       Atom<AtomicStateTag<tyr::formalism::DerivedTag>>,
                                       Atom<AtomicGoalTag<tyr::formalism::StaticTag>>,
                                       Atom<AtomicGoalTag<tyr::formalism::FluentTag>>,
                                       Atom<AtomicGoalTag<tyr::formalism::DerivedTag>>>;

/// The kinds of its repository.
using RepositoryTypes = AtomTypes;

/// The repository of RepositoryTypes (atoms/syntax/repository.hpp), a class of its own.
class Repository;
using RepositoryPtr = std::shared_ptr<Repository>;

template<typename Tag>
using AtomView = urd::index_view<Atom<Tag>, Repository>;

}  // namespace runir::kr::atoms

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/atoms/syntax/repository.cpp (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::atoms::Repository>
{
    using kinds = runir::kr::atoms::RepositoryTypes;
};

#endif
