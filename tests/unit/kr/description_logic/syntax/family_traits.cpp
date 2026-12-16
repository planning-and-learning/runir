// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <concepts>
#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/policy/semantics/execution_repository.hpp>
#include <runir/kr/policy/semantics/execution_data.hpp>
#include <runir/kr/policy/semantics/execution_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::tests::description_logic_family_traits
{
namespace
{

template<typename Category>
concept InputCategory = requires {
    typename kr::description_logic::inputs::Input<Category>;
    typename kr::description_logic::InputIdentifier<Category>;
    typename kr::description_logic::inputs::InputView<Category>;
};

static_assert(InputCategory<kr::description_logic::ConceptTag> && InputCategory<kr::description_logic::RoleTag>);

static_assert(kr::description_logic::ConceptConstructorTag<kr::description_logic::InputTag>);

consteval bool can_checkout_constructors()
{
    return requires(kr::description_logic::Builder& builder) {
        kr::description_logic::checkout<kr::description_logic::Concept<kr::description_logic::SemanticFamily, kr::description_logic::TopTag>>(builder);
    };
}

static_assert(can_checkout_constructors());

}  // namespace
}  // namespace runir::tests::description_logic_family_traits
