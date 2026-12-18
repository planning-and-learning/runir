// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_DECLARATIONS_HPP_
#define RUNIR_KR_MEASURES_DECLARATIONS_HPP_

#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <memory>
#include <string_view>
#include <urd/elements/concepts.hpp>
#include <urd/elements/index.hpp>

/// Measures of sets of object tuples: whether one is nonempty (b_nonempty), its number of tuples (n_count), and the
/// least value in one of its columns (n_min). Their
/// features (outputs/) read a relation feature of any language.
namespace runir::kr::measures
{

struct NonemptyTag
{
    static constexpr auto name = "Nonempty";
    static constexpr auto keyword = "b_nonempty";
};

struct CountTag
{
    static constexpr auto name = "Count";
    static constexpr auto keyword = "n_count";
};

struct MinTag
{
    static constexpr auto name = "Min";
    static constexpr auto keyword = "n_min";
};

/// A measure tag: NonemptyTag, CountTag or MinTag.
template<typename Tag>
concept MeasureTag = std::same_as<Tag, NonemptyTag> || std::same_as<Tag, CountTag> || std::same_as<Tag, MinTag>;

/// A measure of the relation feature it reads (its operand, an input): whether it is nonempty (NonemptyTag), or its
/// number of tuples (CountTag), or the least value in one of its columns (MinTag).
template<MeasureTag Tag>
struct Measure
{
    static constexpr std::string_view name = Tag::name;
    using storage = urd::interned;
};

namespace inputs
{
/// A relation input: the value of the relation feature bound to it (a Feature<Relation> of the features repository, by
/// index).
struct Input
{
    static constexpr std::string_view name = "MeasureInput";
    using storage = urd::interned;
};
}

/// The kinds of its repository.
using RepositoryTypes = boost::mp11::mp_list<inputs::Input, Measure<NonemptyTag>, Measure<CountTag>, Measure<MinTag>>;

/// The repository of RepositoryTypes (measures/syntax/repository.hpp), a class of its own.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

template<MeasureTag Tag>
using MeasureView = urd::index_view<Measure<Tag>, Repository>;

}  // namespace runir::kr::measures

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/measures/syntax/repository.cpp: a source writing or comparing a record calls them instead of compiling them for
/// every record below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::measures::Repository>
{
    using kinds = runir::kr::measures::RepositoryTypes;
};

#endif
