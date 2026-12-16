// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"

#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation_policy.hpp"

namespace runir::kr::description_logic::semantics::detail
{

EvaluationWorkspace& workspace(Builder& builder) noexcept { return builder.workspace(); }

runir::kr::relational::Workspace& database_workspace(EvaluationWorkspace& workspace) noexcept { return workspace.database_workspace(); }

const tyr::formalism::Repository* get_formalism_repository(const DenotationRepository& repository) noexcept
{ return &repository.get<tyr::formalism::Repository>(); }

}  // namespace runir::kr::description_logic::semantics::detail
