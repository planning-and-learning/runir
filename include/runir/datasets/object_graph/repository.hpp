// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_OBJECT_GRAPH_REPOSITORY_HPP_
#define RUNIR_DATASETS_OBJECT_GRAPH_REPOSITORY_HPP_

#include "runir/datasets/object_graph/canonicalization.hpp"
#include "runir/datasets/object_graph/color_data.hpp"
#include "runir/datasets/object_graph/color_view.hpp"
#include "runir/datasets/object_graph/declarations.hpp"
#include "runir/datasets/object_graph/predicate_color_data.hpp"
#include "runir/datasets/object_graph/predicate_color_view.hpp"

#include <boost/mp11.hpp>
#include <cassert>
#include <cstddef>
#include <memory>
#include <optional>
#include <tyr/formalism/repository.hpp>
#include <urd/config.hpp>
#include <utility>
#include <yggdrasil/formalism/declarations.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/nested.hpp>
#include <yggdrasil/formalism/symbol_context.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::datasets
{
/// The symbol types of a color repository.
using ColorTypes = boost::mp11::mp_list<PredicateColor<::tyr::formalism::StaticTag>, PredicateColor<::tyr::formalism::FluentTag>, Color>;

/// Colors, over the planning repository whose predicates they refer to (nested, read only).
class ColorRepository :
    public ygg::formalism::SymbolContext<ColorRepository, ColorTypes, true>,
    public ygg::formalism::Nests<ColorRepository, ygg::formalism::Nested<const ::tyr::formalism::Repository>>
{
    using Base = ygg::formalism::SymbolContext<ColorRepository, ColorTypes, true>;
    using NestsBase = ygg::formalism::Nests<ColorRepository, ygg::formalism::Nested<const ::tyr::formalism::Repository>>;

private:
    std::size_t m_index;

public:
    /// Over the planning repository whose predicates its colors refer to. Numbered by ygg::next_layer(), the process-wide
    /// counter, so that no two contexts share a number.
    explicit ColorRepository(std::shared_ptr<const ::tyr::formalism::Repository> planning_repository) :
        Base(),
        NestsBase(std::move(planning_repository)),
        m_index(ygg::next_layer())
    {
    }

    ColorRepository(const ColorRepository&) = delete;
    ColorRepository& operator=(const ColorRepository&) = delete;
    ColorRepository(ColorRepository&&) = delete;
    ColorRepository& operator=(ColorRepository&&) = delete;
    ~ColorRepository() = default;

    /// The repository's number, as urd's views ask of a context.
    [[nodiscard]] std::size_t layer() const noexcept { return m_index; }

    using Base::view;
    using NestsBase::get;
    using NestsBase::pointer;

    template<typename T>
    std::optional<urd::index_view<T, ColorRepository>> find(const urd::data<T>& data) const noexcept
    {
        using urd::is_canonical;  // the default, for a kind without a canonical form of its own
        assert(is_canonical(data));
        return Base::find(data);
    }

    template<typename T>
    std::pair<urd::index_view<T, ColorRepository>, bool> insert(urd::data<T>& data)
    {
        using urd::canonicalize;  // the default, for a kind without a canonical form of its own
        using urd::is_canonical;
        canonicalize(data);
        assert(is_canonical(data));
        return Base::insert(data);
    }
};

using ColorView = urd::index_view<Color, ColorRepository>;

}  // namespace runir::datasets

// Defined in src/datasets/formatter.cpp.

/// A color: its values as a list.
template<>
struct fmt::formatter<runir::datasets::ColorView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::datasets::ColorView& value, fmt::format_context& context) const;
};

#endif
