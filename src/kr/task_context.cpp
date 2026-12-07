// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/task_context.hpp"

#include "runir/kr/dl/repository.hpp"
#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/ps/base/repository.hpp"
#include "runir/kr/ps/execution_repository.hpp"
#include "runir/kr/ps/execution_repository_instantiations.hpp"
#include "runir/kr/ps/ext/execution_data.hpp"
#include "runir/kr/ps/ext/repository.hpp"
#include "runir/kr/ps/icp/execution_data.hpp"
#include "runir/kr/ps/icp/repository.hpp"

#include <runir/kr/database/syntax/query_repository.hpp>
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
    if (domain_context->base_repository->get<runir::kr::dl::ConstructorRepository>().pointer<tyr::formalism::Repository>()
        != search_context->task->domain().repository())
        throw std::invalid_argument("TaskContext search and domain contexts must belong to the same planning domain.");
    return TaskContextPtr<Kind>(new TaskContext(std::move(domain_context), std::move(search_context)));
}

template<tyr::TaskKind Kind>
TaskContext<Kind>::TaskContext(DomainContextPtr domain_context_, runir::datasets::TaskSearchContextPtr<Kind> search_context_) :
    domain_context(std::move(domain_context_)),
    search_context(std::move(search_context_)),
    dl_builder(),
    dl_denotation_repository(std::make_shared<runir::kr::dl::semantics::DenotationRepository>(search_context->task->repository())),
    control_builder(),
    control_repository(std::make_shared<runir::kr::ps::ControlRepository<runir::kr::ExtFamilyTag>>(dl_denotation_repository, domain_context->ext_repository)),
    execution_builder(),
    execution_repository(
        std::make_shared<runir::kr::ps::ExecutionRepository<runir::kr::ExtFamilyTag, Kind>>(search_context->state_repository, control_repository)),
    icp_control_builder(),
    icp_control_repository(
        std::make_shared<runir::kr::ps::ControlRepository<runir::kr::IcpFamilyTag>>(dl_denotation_repository, domain_context->icp_repository)),
    icp_execution_builder(),
    icp_execution_repository(
        std::make_shared<runir::kr::ps::ExecutionRepository<runir::kr::IcpFamilyTag, Kind>>(search_context->state_repository, icp_control_repository))
{
}

template struct TaskContext<tyr::GroundTag>;
template struct TaskContext<tyr::LiftedTag>;

}  // namespace runir::kr

// The symbols and builders of the library's repositories, which its other sources only declare.
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::ps::ext::ControlRepository, 2)
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::ps::icp::ControlRepository, 1)
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::ps::ext::GroundExecutionRepository, 1)
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::ps::ext::LiftedExecutionRepository, 1)
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::ps::icp::GroundExecutionRepository, 1)
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::ps::icp::LiftedExecutionRepository, 1)
YGG_FORMALISM_BUILDER(, runir::kr::ps::ext::ControlBuilder, 8)
YGG_FORMALISM_BUILDER(, runir::kr::ps::icp::ControlBuilder, 7)
YGG_FORMALISM_BUILDER(, runir::kr::ps::ext::GroundExecutionBuilder, 14)
YGG_FORMALISM_BUILDER(, runir::kr::ps::ext::LiftedExecutionBuilder, 14)
YGG_FORMALISM_BUILDER(, runir::kr::ps::icp::GroundExecutionBuilder, 13)
YGG_FORMALISM_BUILDER(, runir::kr::ps::icp::LiftedExecutionBuilder, 13)
YGG_FORMALISM_INTERNING(, runir::kr::ps::ext::ControlBuilder, 0, 8)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::ps::ext::ControlBuilder, 0, 8)
YGG_FORMALISM_INTERNING(, runir::kr::ps::icp::ControlBuilder, 0, 7)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::ps::icp::ControlBuilder, 0, 7)
YGG_FORMALISM_INTERNING(, runir::kr::ps::ext::GroundExecutionBuilder, 0, 14)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::ps::ext::GroundExecutionBuilder, 0, 14)
YGG_FORMALISM_INTERNING(, runir::kr::ps::ext::LiftedExecutionBuilder, 0, 14)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::ps::ext::LiftedExecutionBuilder, 0, 14)
YGG_FORMALISM_INTERNING(, runir::kr::ps::icp::GroundExecutionBuilder, 0, 13)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::ps::icp::GroundExecutionBuilder, 0, 13)
YGG_FORMALISM_INTERNING(, runir::kr::ps::icp::LiftedExecutionBuilder, 0, 13)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::ps::icp::LiftedExecutionBuilder, 0, 13)
// Interning a program state being built, through a view of its builder.
YGG_FORMALISM_VIEW_INTERNING_OF(, runir::kr::ps::ext::GroundExecutionBuilder, runir::kr::ps::ext::ProgramState<tyr::GroundTag>)
YGG_FORMALISM_VIEW_INTERNING_OF(, runir::kr::ps::ext::LiftedExecutionBuilder, runir::kr::ps::ext::ProgramState<tyr::LiftedTag>)
