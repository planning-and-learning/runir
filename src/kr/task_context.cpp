// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/task_context.hpp"

#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/policy/semantics/execution_repository.hpp"
#include "runir/kr/policy/semantics/execution_repository_instantiations.hpp"
#include "runir/kr/policy/semantics/execution_data.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <runir/kr/relational/syntax/repository.hpp>
#include <stdexcept>
#include <tyr/planning/states/state_builder.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <utility>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr
{

template<tyr::TaskKind Kind>
TaskContextPtr<Kind> TaskContext<Kind>::create(DomainContextPtr domain_context, runir::datasets::TaskSearchContextPtr<Kind> search_context)
{
    if (!domain_context)
        throw std::invalid_argument("TaskContext requires a domain context.");
    if (!search_context || !search_context->task || !search_context->execution_context || !search_context->axiom_evaluator || !search_context->state_repository
        || !search_context->successor_generator)
        throw std::invalid_argument("TaskContext requires a fully initialized search context.");
    if (domain_context->policy_repository->get<runir::kr::features::Repository>().get<runir::kr::description_logic::Repository>().pointer<tyr::formalism::Repository>()
        != search_context->task->domain().repository())
        throw std::invalid_argument("TaskContext search and domain contexts must belong to the same planning domain.");
    return TaskContextPtr<Kind>(new TaskContext(std::move(domain_context), std::move(search_context)));
}

template<tyr::TaskKind Kind>
TaskContext<Kind>::TaskContext(DomainContextPtr domain_context_, runir::datasets::TaskSearchContextPtr<Kind> search_context_) :
    domain_context(std::move(domain_context_)),
    search_context(std::move(search_context_)),
    description_logic_builder(),
    description_logic_denotation_repository(std::make_shared<runir::kr::description_logic::semantics::DenotationRepository>(search_context->task->repository())),
    control_builder(),
    control_repository(std::make_shared<runir::kr::policy::ControlRepository>(description_logic_denotation_repository, domain_context->policy_repository)),
    execution_builder(),
    execution_repository(
        std::make_shared<runir::kr::policy::ExecutionRepository<Kind>>(search_context->state_repository, control_repository))
{
}

template struct TaskContext<tyr::GroundTag>;
template struct TaskContext<tyr::LiftedTag>;

}  // namespace runir::kr

// The symbols and builders of the library's repositories, which its other sources only declare.
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::policy::ControlRepository, 3)
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::policy::GroundExecutionRepository, 1)
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::policy::LiftedExecutionRepository, 1)
YGG_FORMALISM_BUILDER(, runir::kr::policy::ControlBuilder, 9)
YGG_FORMALISM_BUILDER(, runir::kr::policy::GroundExecutionBuilder, 15)
YGG_FORMALISM_BUILDER(, runir::kr::policy::LiftedExecutionBuilder, 15)
YGG_FORMALISM_INTERNING(, runir::kr::policy::ControlBuilder, 0, 9)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::policy::ControlBuilder, 0, 9)
YGG_FORMALISM_INTERNING(, runir::kr::policy::GroundExecutionBuilder, 0, 15)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::policy::GroundExecutionBuilder, 0, 15)
YGG_FORMALISM_INTERNING(, runir::kr::policy::LiftedExecutionBuilder, 0, 15)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::policy::LiftedExecutionBuilder, 0, 15)
// Interning a program state being built, through a view of its builder.
YGG_FORMALISM_VIEW_INTERNING_OF(, runir::kr::policy::GroundExecutionBuilder, runir::kr::policy::ProgramState<tyr::GroundTag>)
YGG_FORMALISM_VIEW_INTERNING_OF(, runir::kr::policy::LiftedExecutionBuilder, runir::kr::policy::ProgramState<tyr::LiftedTag>)
