// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/kr/description_logic/serialization.hpp"

#include <runir/kr/description_logic/semantics/call_arguments_view.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_view.hpp>
#include <runir/kr/description_logic/semantics/register_values_view.hpp>

namespace runir::kr::description_logic
{
void bind_denotation_serialization()
{
    using DenotationViews =
        boost::mp11::mp_append<boost::mp11::mp_transform<runir::kr::description_logic::semantics::DenotationView, runir::kr::description_logic::ValueCategoryTags>,
                               boost::mp11::mp_list<runir::kr::description_logic::semantics::RegisterValuesView, runir::kr::description_logic::semantics::CallArgumentsView>>;
    ygg::python::bind_serialization(DenotationViews {});
}
}  // namespace runir::kr::description_logic
