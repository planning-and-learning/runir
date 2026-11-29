// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_TASK_CONTEXT_HPP_
#define RUNIR_KR_TASK_CONTEXT_HPP_

#include "runir/datasets/task_class.hpp"
#include "runir/kr/dl/semantics/builder.hpp"
#include "runir/kr/dl/semantics/declarations.hpp"
#include "runir/kr/domain_context.hpp"
#include "runir/kr/ps/ext/execution_declarations.hpp"
#include "runir/kr/ps/ext/execution_repository_types.hpp"
#include "runir/kr/ps/icp/execution_declarations.hpp"
#include "runir/kr/ps/icp/execution_repository_types.hpp"

#include <memory>

namespace runir::kr
{

template<tyr::TaskKind Kind>
struct TaskContext
{
    DomainContextPtr domain_context;
    runir::datasets::TaskSearchContextPtr<Kind> search_context;
    runir::kr::dl::semantics::Builder dl_builder;
    runir::kr::dl::semantics::DenotationRepositoryPtr dl_denotation_repository;
    runir::kr::ps::ext::ControlBuilder control_builder;
    runir::kr::ps::ControlRepositoryPtr<runir::kr::ExtFamilyTag> control_repository;
    runir::kr::ps::ext::ExecutionBuilder<Kind> execution_builder;
    runir::kr::ps::ExecutionRepositoryPtr<runir::kr::ExtFamilyTag, Kind> execution_repository;

    runir::kr::ps::icp::ControlBuilder icp_control_builder;
    runir::kr::ps::ControlRepositoryPtr<runir::kr::IcpFamilyTag> icp_control_repository;
    runir::kr::ps::icp::ExecutionBuilder<Kind> icp_execution_builder;
    runir::kr::ps::ExecutionRepositoryPtr<runir::kr::IcpFamilyTag, Kind> icp_execution_repository;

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
