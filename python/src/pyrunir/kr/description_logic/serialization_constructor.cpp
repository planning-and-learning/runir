// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module.hpp"
#include "pyrunir/kr/description_logic/serialization.hpp"

#include <runir/kr/description_logic/syntax/record_view.hpp>
#include <runir/kr/description_logic/syntax/repository.hpp>

namespace runir::kr::description_logic
{
void bind_constructor_serialization()
{
    using Types = boost::mp11::mp_append<runir::kr::description_logic::ConstructorTypes, runir::kr::description_logic::InputTypes>;
    ygg::python::bind_serialization(ygg::python::index_views<runir::kr::description_logic::Repository, Types> {});
}
}  // namespace runir::kr::description_logic

namespace ygg::serialization
{
template void describe_fields(DictionaryWriter<runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag>>& ar,
                              std::type_identity<runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag>> type);
template void describe_fields(DictionaryWriter<runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag>>& ar,
                              std::type_identity<runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag>> type);
}  // namespace ygg::serialization
