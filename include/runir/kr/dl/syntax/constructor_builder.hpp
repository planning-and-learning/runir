// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_CONSTRUCTOR_BUILDER_HPP_
#define RUNIR_KR_DL_SYNTAX_CONSTRUCTOR_BUILDER_HPP_

#include "runir/kr/dl/syntax/constructor_data.hpp"

#include <boost/mp11/list.hpp>
#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace runir::kr::dl
{
/// The semantic family's member types in a builder read through C: its operands children of constructors, its
/// arguments, vertices and edges children of constructors or queries.
template<typename C>
struct family_children<SemanticFamily, C>
{
    template<CategoryTag Category>
    using Operand = urd::child<Constructor<Category>, C>;

    using Argument = urd::child_variant<boost::mp11::mp_list<Constructor<ConceptTag>, Constructor<RoleTag>, Query<>>, C>;
    using Vertex = urd::child_variant<boost::mp11::mp_list<Constructor<ConceptTag>, Query<>>, C>;
    using Edge = urd::child_variant<boost::mp11::mp_list<Constructor<RoleTag>, Query<>>, C>;
};
}  // namespace runir::kr::dl

namespace urd
{

/// The builder of Constructor: its record's members, each the counterpart of its record's.
template<runir::kr::dl::CategoryTag Category, typename C>
struct builder<runir::kr::dl::Constructor<Category>, C>
{
    urd::key<runir::kr::dl::Constructor<Category>> index;
    urd::child_variant<runir::kr::dl::detail::ConstructorDataTypes<Category>, C> variant;
    bool is_static;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"variant", &builder::variant>, urd::field<"is_static", &builder::is_static>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::variant> {}; }
};

}  // namespace urd

#endif
