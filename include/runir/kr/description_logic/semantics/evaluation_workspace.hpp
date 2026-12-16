// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SEMANTICS_EVALUATION_WORKSPACE_HPP_
#define RUNIR_SEMANTICS_EVALUATION_WORKSPACE_HPP_

#include "runir/kr/description_logic/declarations.hpp"

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <runir/kr/relational/semantics/distance.hpp>
#include <runir/kr/relational/semantics/generic_join.hpp>
#include <runir/kr/relational/semantics/operations.hpp>
#include <span>
#include <tuple>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <urd/repr/maps/postings.hpp>
#include <urd/repr/sequences/segmented.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::description_logic::semantics
{

class EvaluationWorkspace
{
private:
    runir::kr::relational::Workspace m_database_workspace;

public:
    EvaluationWorkspace() = default;

    auto& database_workspace() noexcept { return m_database_workspace; }
};

}

#endif
