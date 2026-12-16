// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_TASK_CONTEXT_HPP_
#define RUNIR_KR_TASK_CONTEXT_HPP_

#include "runir/datasets/task_class.hpp"
#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/domain_context.hpp"
#include "runir/kr/policy/semantics/execution_declarations.hpp"
#include "runir/kr/policy/semantics/execution_repository_types.hpp"

#include <memory>

namespace runir::kr
{

template<tyr::TaskKind Kind>
struct TaskContext
{
    DomainContextPtr domain_context;
    runir::datasets::TaskSearchContextPtr<Kind> search_context;
    runir::kr::description_logic::semantics::Builder description_logic_builder;
    runir::kr::description_logic::semantics::DenotationRepositoryPtr description_logic_denotation_repository;
    runir::kr::policy::ControlBuilder control_builder;
    runir::kr::policy::ControlRepositoryPtr control_repository;
    runir::kr::policy::ExecutionBuilder<Kind> execution_builder;
    runir::kr::policy::ExecutionRepositoryPtr<Kind> execution_repository;

    TaskContext(const TaskContext&) = delete;
    TaskContext& operator=(const TaskContext&) = delete;
    TaskContext(TaskContext&&) = delete;
    TaskContext& operator=(TaskContext&&) = delete;
    ~TaskContext() = default;

    static TaskContextPtr<Kind> create(DomainContextPtr domain_context, runir::datasets::TaskSearchContextPtr<Kind> search_context);

private:
    TaskContext(DomainContextPtr domain_context, runir::datasets::TaskSearchContextPtr<Kind> search_context);
};

extern template struct TaskContext<tyr::GroundTag>;
extern template struct TaskContext<tyr::LiftedTag>;

}  // namespace runir::kr

#endif
