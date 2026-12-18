// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_DATALOG_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/datalog/outputs/syntax/feature_data.hpp"
#include "runir/kr/datalog/declarations.hpp"
#include "runir/kr/datalog/inputs/syntax/input_view.hpp"
#include "runir/kr/datalog/syntax/relation_symbol_view.hpp"
#include "runir/kr/datalog/syntax/atom_view.hpp"
#include "runir/kr/datalog/syntax/aggregate_view.hpp"
#include "runir/kr/datalog/syntax/rule_view.hpp"
#include "runir/kr/datalog/syntax/program_view.hpp"

#include <algorithm>
#include <cstddef>
#include <ranges>
#include <stdexcept>
#include <urd/elements/view.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::datalog::outputs::Program, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// The program's rules, in the repository's Repository.
    auto program() const noexcept
    {
        return self().context().template get<runir::kr::datalog::Repository>().view(
            urd::index<runir::kr::datalog::Program>(self().template member<&urd::record_of<V>::program>()));
    }

    /// The input of each input slot, in the repository's Repository.
    auto inputs() const noexcept
    {
        return self().template member<&urd::record_of<V>::inputs>()
               | std::views::transform([repository = &self().context().template get<runir::kr::datalog::Repository>()](ygg::uint_t input)
                                       { return repository->view(urd::index<runir::kr::datalog::inputs::Input>(input)); });
    }

    /// The heads that features read, in the repository's Repository.
    auto outputs() const noexcept
    {
        return self().template member<&urd::record_of<V>::outputs>()
               | std::views::transform([repository = &self().context().template get<runir::kr::datalog::Repository>()](ygg::uint_t relation)
                                       { return repository->view(urd::index<runir::kr::datalog::RelationSymbol>(relation)); });
    }
};

template<runir::kr::features::FeatureTag Category, typename V>
struct view_mixin<runir::kr::datalog::outputs::ConcreteFeature<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto program() const noexcept { return self().template member<&urd::record_of<V>::program>(); }

    /// The head it reads, in the repository's Repository.
    auto relation() const noexcept
    {
        return self().context().template get<runir::kr::datalog::Repository>().view(
            urd::index<runir::kr::datalog::RelationSymbol>(self().template member<&urd::record_of<V>::relation>()));
    }

    /// The position of its head among its program's outputs.
    [[nodiscard]] std::size_t output() const
    {
        const auto relation = self().template member<&urd::record_of<V>::relation>();
        auto position = std::size_t { 0 };
        for (const auto output : program().outputs())
        {
            if (output.index().value == relation)
                return position;
            ++position;
        }
        throw std::logic_error("Datalog feature: its head is not an output of its program.");
    }
};

}  // namespace urd

namespace runir::kr::datalog::outputs
{

/// The syntactic complexity of a Datalog feature: 1, a head read by name.
// ponytail: the program's rules are not counted; count them if complexity should rank Datalog features.
template<runir::kr::features::FeatureTag Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& /*view*/)
{ return 1; }

/// Calls visit(input) with the input of each input slot of its program.
template<runir::kr::features::FeatureTag Category, typename C, typename Visit>
void for_each_input(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{
    for (const auto input : feature.program().inputs())
        visit(input);
}

/// Whether a Datalog feature is static: its program's, static where every input is.
template<runir::kr::features::FeatureTag Category, typename C>
bool is_static(urd::index_view<ConcreteFeature<Category>, C> feature)
{ return std::ranges::all_of(feature.program().inputs(), [](auto input) { return input.is_static(); }); }

/// The arity of a Datalog relation feature: its head's.
template<typename C>
std::size_t arity(const urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C>& view)
{ return view.relation().arity(); }

}  // namespace runir::kr::datalog::outputs

/// A Datalog feature: the head it reads. Defined in src/kr/datalog/syntax/formatter.cpp.
template<runir::kr::datalog::outputs::OutputCategory Category>
struct fmt::formatter<urd::index_view<runir::kr::datalog::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::datalog::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value, fmt::format_context& context) const;
};

#endif
