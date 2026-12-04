// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_PREDICATE_COLOR_DATA_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_PREDICATE_COLOR_DATA_HPP_

#include "runir/datasets/object_graph/declarations.hpp"

#include <tyr/formalism/predicate_data.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<::tyr::formalism::FactKind T>
struct data<runir::datasets::PredicateColor<T>>
{
    urd::key<runir::datasets::PredicateColor<T>> index;
    urd::index<::tyr::formalism::Predicate<T>> predicate;
    ygg::uint_t argument_position = 0;
    /// Where the predicate occurs (the state, the goal). Not named `context`: that is a view's repository.
    runir::datasets::PredicateContext predicate_context {};

    data() = default;

    data(urd::index<::tyr::formalism::Predicate<T>> predicate_, ygg::uint_t argument_position_, runir::datasets::PredicateContext predicate_context_) noexcept :
        index(),
        predicate(predicate_),
        argument_position(argument_position_),
        predicate_context(predicate_context_)
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"predicate", &data::predicate>,
                           urd::field<"argument_position", &data::argument_position>,
                           urd::field<"predicate_context", &data::predicate_context>> {};
    }

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::predicate, &data::argument_position, &data::predicate_context> {}; }

    static constexpr auto cista_members() noexcept
    { return urd::Members<&data::index, &data::predicate, &data::argument_position, &data::predicate_context> {}; }

    [[nodiscard]] urd::key<runir::datasets::PredicateColor<T>> key() const noexcept { return urd::key<runir::datasets::PredicateColor<T>>(index); }
};

}  // namespace urd

#endif
