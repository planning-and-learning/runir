// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_DESCRIPTION_LOGIC_SERIALIZATION_HPP_
#define PYRUNIR_KR_DESCRIPTION_LOGIC_SERIALIZATION_HPP_

#include <boost/mp11.hpp>
#include <runir/kr/description_logic/syntax/constructor_data.hpp>
#include <runir/kr/description_logic/declarations.hpp>
#include <type_traits>
#include <urd/elements/view.hpp>
#include <yggdrasil/python/serialization.hpp>
#include <yggdrasil/serialization/dictionaries.hpp>

/// Writing a constructor of any kind writes the record it holds, and so every kind below it: instantiated once,
/// in kr/description_logic/serialization_constructor.cpp, instead of in every source that writes a record holding one (brokkr's template
/// rules, rule 24). The generic describe_fields of a record's view (yggdrasil/serialization/fields.hpp), extern here.
namespace ygg::serialization
{
template<typename T>
using DictionaryWriter = FieldWriter<Dictionaries::Archive, T>;

extern template void describe_fields(DictionaryWriter<runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag>>& ar,
                                     std::type_identity<runir::kr::description_logic::ConstructorView<runir::kr::description_logic::ConceptTag>> type);
extern template void describe_fields(DictionaryWriter<runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag>>& ar,
                                     std::type_identity<runir::kr::description_logic::ConstructorView<runir::kr::description_logic::RoleTag>> type);
}  // namespace ygg::serialization

#endif
