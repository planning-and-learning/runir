// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/kr/dl/serialization.hpp"

#include <runir/kr/dl/syntax/query_view.hpp>
#include <runir/kr/dl/syntax/record_view.hpp>
#include <runir/kr/dl/syntax/repository.hpp>

namespace runir::kr::dl
{
void bind_numerical_serialization()
{ ygg::python::bind_serialization(ygg::python::index_views<runir::kr::dl::ConstructorRepository, runir::kr::dl::NumericalTypes> {}); }
}  // namespace runir::kr::dl
