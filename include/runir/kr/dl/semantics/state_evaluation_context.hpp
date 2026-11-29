// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_DL_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/semantics/call_arguments_view.hpp"
#include "runir/kr/dl/semantics/declarations.hpp"
#include "runir/kr/dl/semantics/evaluation_storage.hpp"
#include "runir/kr/dl/semantics/register_values_builder.hpp"
#include "runir/kr/dl/semantics/register_values_view.hpp"
#include "runir/kr/dl/semantics/register_values_view_concepts.hpp"

#include <array>
#include <concepts>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <utility>
#include <variant>

namespace runir::kr::dl::semantics
{

namespace detail
{

/// Defined in the library, so that the contexts need only declarations of their resources.
EvaluationWorkspace& get_workspace(Builder& builder) noexcept;
const tyr::formalism::Repository* get_formalism_repository(const DenotationRepository& repository) noexcept;
const urd::builder<RegisterValues, DenotationRepository>& empty_register_values() noexcept;
[[noreturn]] void throw_unbound_register(size_t index, size_t count);
[[noreturn]] void throw_unbound_argument(size_t index, size_t count);
[[noreturn]] void throw_unbound_arguments();

}  // namespace detail

/// Evaluation reads state contents; it does not require registered state identity.
template<typename Context, typename Kind>
concept StateEvaluationResourcesConcept = tyr::TaskKind<Kind> && requires(Context& context, const Context& const_context) {
    { const_context.get_state() } -> tyr::planning::StateBuilderViewConcept<Kind>;
    { context.get_builder() } -> std::same_as<Builder&>;
    { context.get_denotation_repository() } -> std::same_as<DenotationRepository&>;
    { context.get_workspace() } -> std::same_as<EvaluationWorkspace&>;
    { context.get_caches() } -> std::same_as<DenotationCaches&>;
    { const_context.registers() } -> std::same_as<RegisterValuesChild>;
    { const_context.has_arguments() } -> std::same_as<bool>;
    { const_context.arguments() } -> std::same_as<CallArgumentsView>;
};

/// Recursive contexts retain their family, task kind, resources, and navigation.
template<typename Context, typename Kind>
concept StateEvaluationNavigationConcept = StateEvaluationResourcesConcept<Context, Kind> && requires(const Context& context) {
    { context.for_result(false) } -> std::same_as<Context>;
    { context.child_context() } -> std::same_as<Context>;
};

template<typename Context, typename Kind>
concept StateEvaluationContextConcept =
    StateEvaluationResourcesConcept<std::remove_reference_t<Context>, Kind> && requires(const std::remove_reference_t<Context>& context) {
        { context.for_result(false) } -> StateEvaluationNavigationConcept<Kind>;
        { context.child_context() } -> StateEvaluationNavigationConcept<Kind>;
    };

/// Every context carries registers and call arguments. Registers are empty and arguments absent unless a program binds
/// them; evaluating a register or an argument that the context does not bind throws.
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S = tyr::planning::SharedStateBuilderView<Kind>>
class StateEvaluationContext
{
private:
    S m_state;
    Builder* m_builder;
    DenotationCaches* m_caches;
    std::array<DenotationRepository*, 2> m_denotations;
    EvaluationStorage* m_intermediates;
    /// Registers as their child holds them (interned, built, or a record not interned yet), read without copying.
    RegisterValuesChild m_registers;

    std::optional<CallArgumentsView> m_arguments;
    bool m_result_is_static = false;

    void select_result(bool is_static) noexcept { m_result_is_static = is_static; }

    void select_children() noexcept
    {
        m_caches = &m_intermediates->get_caches();
        m_denotations = { &m_intermediates->get_denotation_repository(false), &m_intermediates->get_denotation_repository(true) };
    }

    void validate_inputs() const
    {
        const auto* repository = m_state.formalism_repository().get();
        if (m_arguments && detail::get_formalism_repository(m_arguments->context()) != repository)
            throw std::invalid_argument("Evaluation requires arguments for the same planning task.");
        if (&urd::visit_view(m_registers,
                             [](const auto& registers) -> const tyr::formalism::Repository&
                             { return registers.context().template get<tyr::formalism::Repository>(); })
            != repository)
            throw std::invalid_argument("Evaluation requires registers for the same planning task.");
    }

    /// Retains computed roots in an existing repository while children use reusable storage.
    void select_roots(DenotationCaches& caches, DenotationRepository& repository)
    {
        if (detail::get_formalism_repository(repository) != m_state.formalism_repository().get())
            throw std::invalid_argument("Evaluation requires a result repository for the same planning task.");
        m_caches = &caches;
        m_denotations = { &repository, &repository };
    }

    /// A reading of register values as the variant of the views of its forms.
    template<urd::ReadsAs<RegisterValues> R>
    static RegisterValuesChild forms_of(const R& registers)
    {
        return urd::visit_view(registers, [](const auto& form) -> RegisterValuesChild { return form; });
    }

    StateEvaluationContext(S state, Builder& builder, EvaluationStorage& storage, RegisterValuesChild registers, std::optional<CallArgumentsView> arguments) :
        m_state(std::move(state)),
        m_builder(&builder),
        m_caches(&storage.get_caches()),
        m_denotations { &storage.get_denotation_repository(false), &storage.get_denotation_repository(true) },
        m_intermediates(&storage),
        m_registers(registers),
        m_arguments(arguments)
    {
        if (storage.get_denotation_repository(false).template get_ptr<tyr::formalism::Repository>() != m_state.formalism_repository())
            throw std::invalid_argument("Evaluation requires a result repository for the same planning task.");
    }

public:
    using KindType = Kind;

    /// Outside a program: no registers bound (empty) and no arguments.
    StateEvaluationContext(const S& state, Builder& builder, EvaluationStorage& storage) :
        StateEvaluationContext(state,
                               builder,
                               storage,
                               RegisterValuesBuilderView(&detail::empty_register_values(), &storage.get_denotation_repository(false)),
                               std::nullopt)
    {
    }

    /// Retain computed roots in an existing repository while children use reusable storage.
    StateEvaluationContext(const S& state, Builder& builder, DenotationCaches& caches, DenotationRepository& repository, EvaluationStorage& intermediates) :
        StateEvaluationContext(state, builder, intermediates)
    { select_roots(caches, repository); }

    /// In a program: its arguments, and its registers as read (a view, or a builder's child resolved).
    template<urd::ReadsAs<RegisterValues> R>
    StateEvaluationContext(S state, Builder& builder, EvaluationStorage& storage, CallArgumentsView arguments, const R& registers) :
        StateEvaluationContext(std::move(state), builder, storage, forms_of(registers), arguments)
    { validate_inputs(); }

    template<urd::ReadsAs<RegisterValues> R>
    StateEvaluationContext(S state,
                           Builder& builder,
                           DenotationCaches& caches,
                           DenotationRepository& repository,
                           EvaluationStorage& intermediates,
                           CallArgumentsView arguments,
                           const R& registers) :
        StateEvaluationContext(std::move(state), builder, intermediates, arguments, registers)
    { select_roots(caches, repository); }

    [[nodiscard]] const S& get_state() const noexcept { return m_state; }

    Builder& get_builder() noexcept { return *m_builder; }

    [[nodiscard]] DenotationRepository& get_denotation_repository(bool is_static) const noexcept { return *m_denotations[is_static]; }

    [[nodiscard]] DenotationRepository& get_denotation_repository() const noexcept { return get_denotation_repository(m_result_is_static); }

    EvaluationWorkspace& get_workspace() noexcept { return detail::get_workspace(*m_builder); }

    DenotationCaches& get_caches() noexcept { return *m_caches; }

    [[nodiscard]] RegisterValuesChild registers() const noexcept { return m_registers; }

    [[nodiscard]] bool has_arguments() const noexcept { return m_arguments.has_value(); }

    [[nodiscard]] CallArgumentsView arguments() const
    {
        if (!m_arguments)
            detail::throw_unbound_arguments();
        return *m_arguments;
    }

    /// Copies only borrowed views and references; result payloads stay put.
    [[nodiscard]] StateEvaluationContext for_result(bool is_static) const noexcept
    {
        auto result = *this;
        result.select_result(is_static);
        return result;
    }

    /// Recursive results use the reusable intermediate caches and repositories.
    [[nodiscard]] StateEvaluationContext child_context() const noexcept
    {
        auto result = *this;
        result.select_children();
        return result;
    }
};

/// The value of a register, which only programs bind.
template<ConceptOrRoleTag Category, typename Context>
auto register_value(const Context& context, RegisterIdentifier<Category> identifier)
{
    return urd::visit_view(context.registers(),
                           [identifier](const auto& registers)
                           {
                               const auto count = static_cast<std::size_t>(std::ranges::size(registers.template values<Category>()));
                               if (ygg::uint_t(identifier.value) >= count)
                                   detail::throw_unbound_register(ygg::uint_t(identifier.value), count);
                               return registers.at(identifier);
                           });
}

/// The value of a call argument, which only ext programs bind.
template<CategoryTag Category, typename Context>
auto argument_value(const Context& context, ArgumentIdentifier<Category> identifier)
{
    const auto values = context.arguments().template arguments<Category>();
    if (ygg::uint_t(identifier.value) >= values.size())
        detail::throw_unbound_argument(ygg::uint_t(identifier.value), values.size());
    return values[ygg::uint_t(identifier.value)];
}

}

#endif
