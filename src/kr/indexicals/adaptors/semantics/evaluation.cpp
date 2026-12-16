// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/indexicals/adaptors/semantics/evaluation.hpp"

#include <stdexcept>
#include <string>

namespace runir::kr::indexicals::adaptors::detail
{

void throw_unbound_register(std::size_t index, std::size_t count)
{
    throw std::invalid_argument("Indexical evaluation: register " + std::to_string(index) + " is not bound; the context binds " + std::to_string(count)
                                + " registers of its category (only programs bind registers).");
}

void throw_unbound_argument(std::size_t index, std::size_t count)
{
    throw std::invalid_argument("Indexical evaluation: argument " + std::to_string(index) + " is not bound; the context binds " + std::to_string(count)
                                + " arguments of its category (only policy programs bind arguments).");
}

void throw_unbound_indexicals()
{ throw std::invalid_argument("Indexical evaluation: the context binds no registers or call arguments (only policy programs bind them)."); }

}  // namespace runir::kr::indexicals::adaptors::detail
