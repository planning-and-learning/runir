// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module_fixtures.hpp"

#include "fixtures.hpp"

#include <runir/kr/description_logic/syntax/repository.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <yggdrasil/serialization/json.hpp>

namespace runir::tests
{

auto formatter_fragment(std::string_view name) -> std::string
{
    static const auto fixture = load_fixture_json("kr/policy/formatter_fragments.json");
    return ygg::common::as_string(ygg::common::as_object(fixture, "formatter_fragments"), name, "formatter_fragments");
}

auto create_memory_state(kr::policy::Repository& repository, const std::string& name) -> kr::policy::MemoryStateView
{
    auto data = urd::data<kr::policy::MemoryState>(name);
    return repository.insert(data).first;
}

auto make_module_data(kr::policy::Repository& repository, const std::string& name) -> urd::data<kr::policy::Module>
{
    auto symbol_data = urd::data<kr::policy::ModuleSymbol>(name);
    const auto symbol = repository.insert(symbol_data).first;
    auto data = urd::data<kr::policy::Module>();
    data.symbol = symbol.index();
    return data;
}

auto create_module(kr::policy::Repository& repository,
                   const std::string& name,
                   kr::policy::MemoryStateView entry,
                   std::initializer_list<kr::policy::MemoryStateView> memory_states) -> kr::policy::ModuleView
{
    auto data = make_module_data(repository, name);
    data.entry_memory_state = entry.index();
    for (auto state : memory_states)
        data.memory_states.push_back(state.index());
    kr::policy::canonicalize(data);
    return repository.insert(data).first;
}

auto create_program(kr::policy::Repository& repository, kr::policy::ModuleView entry, std::initializer_list<kr::policy::ModuleView> modules)
    -> kr::policy::ProgramView
{
    auto data = urd::data<kr::policy::Program>();
    data.entry_mod = entry.index();
    for (auto module_ : modules)
        data.modules.push_back(module_.index());
    return repository.insert(data).first;
}

auto create_top_concept(kr::description_logic::Repository& repository) -> kr::description_logic::ConstructorView<kr::description_logic::ConceptTag>
{
    auto top_data = urd::data<kr::description_logic::Concept<kr::description_logic::SemanticFamily, kr::description_logic::TopTag>>();
    const auto top = repository.insert(top_data).first;
    auto constructor_data = urd::data<kr::description_logic::Constructor<kr::description_logic::ConceptTag>>(top.index(), false);
    return repository.insert(constructor_data).first;
}

}  // namespace runir::tests
