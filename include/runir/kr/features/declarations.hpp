// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DECLARATIONS_HPP_
#define RUNIR_KR_FEATURES_DECLARATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/features/categories.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <memory>
#include <string_view>
#include <type_traits>
#include <cstddef>
#include <urd/elements/concepts.hpp>
#include <urd/elements/view_decl.hpp>

namespace runir::kr::features
{

/// The feature category of a DL category (a concept or a role is a set of object tuples, of arity 1 or 2), or of a
/// feature category (itself).
template<typename Category>
    requires(runir::kr::description_logic::ConceptOrRoleTag<Category> || FeatureTag<Category>)
using feature_category_t = std::conditional_t<std::same_as<Category, runir::kr::description_logic::ConceptTag> || std::same_as<Category, runir::kr::description_logic::RoleTag>,
                                              RelationTag,
                                              Category>;

/// How features are evaluated over states: each state from scratch (Full), or from the values of the previous one
/// (Delta).
struct FullEvaluationTag
{
    static constexpr auto name = "Full";
};

struct DeltaEvaluationTag
{
    static constexpr auto name = "Delta";
};

template<typename T>
concept EvaluationModeTag = std::same_as<T, FullEvaluationTag> || std::same_as<T, DeltaEvaluationTag>;

/// A feature of FeatureTag: a concrete feature of any feature language.
template<typename FeatureTag>
struct Feature
{
    static constexpr std::string_view name = urd::joined_name<"Feature", FeatureTag::name>;
    using storage = urd::interned;
};

/// An input of a language: the slot naming the Feature<C> bound to it. Its identifier is that feature's index, kept in the
/// language's records as a number (urd does not resolve it through the language repository); the language repository's
/// features() views it (an input's feature()).
template<FeatureTag Category>
struct InputSlot
{
    static constexpr std::string_view name = urd::joined_name<"InputSlot", Category::name>;
};

template<FeatureTag Category>
using InputIdentifier = urd::index<InputSlot<Category>>;

/// Register and argument columns in a module's rows of values (features::ValueRow): a register's bound flag, its objects
/// after it; an argument's value. A register holds a tuple of objects (a relation's element) or none; an argument is a
/// feature value of its category.
struct RegisterSlot
{
    static constexpr std::string_view name = "RegisterSlot";
};

template<FeatureTag Category>
struct ArgumentSlot
{
    static constexpr std::string_view name = urd::joined_name<"ArgumentSlot", Category::name>;
};

using RegisterIdentifier = urd::index<RegisterSlot>;

template<FeatureTag Category>
using ArgumentIdentifier = urd::index<ArgumentSlot<Category>>;

/// The features: Feature<C> and every language's concrete features, over the language repositories (nested), which keep
/// a pointer back to it (syntax/repository.hpp). What policies and classifiers read.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

}  // namespace runir::kr::features

/// Input, register and argument identifiers are positions, not references to stored records: a view reads them as they are.
template<>
struct urd::resolution<urd::index<runir::kr::features::RegisterSlot>> : urd::resolution<std::size_t>
{
    template<typename C>
    static const urd::index<runir::kr::features::RegisterSlot>& of(const urd::index<runir::kr::features::RegisterSlot>& at, const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

template<runir::kr::features::FeatureTag Category>
struct urd::resolution<urd::index<runir::kr::features::ArgumentSlot<Category>>> : urd::resolution<std::size_t>
{
    template<typename C>
    static const urd::index<runir::kr::features::ArgumentSlot<Category>>& of(const urd::index<runir::kr::features::ArgumentSlot<Category>>& at,
                                                                             const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

template<runir::kr::features::FeatureTag Category>
struct urd::resolution<urd::index<runir::kr::features::InputSlot<Category>>> : urd::resolution<std::size_t>
{
    template<typename C>
    static const urd::index<runir::kr::features::InputSlot<Category>>& of(const urd::index<runir::kr::features::InputSlot<Category>>& at,
                                                                          const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

#endif
