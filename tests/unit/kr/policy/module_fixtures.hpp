// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_TESTS_UNIT_KR_POLICY_MODULE_FIXTURES_HPP_
#define RUNIR_TESTS_UNIT_KR_POLICY_MODULE_FIXTURES_HPP_

#include <initializer_list>
#include <runir/kr/policy/declarations.hpp>
#include <string>
#include <string_view>

namespace runir::tests
{

auto formatter_fragment(std::string_view name) -> std::string;

auto create_memory_state(kr::policy::Repository& repository, const std::string& name) -> kr::policy::MemoryStateView;

auto make_module_data(kr::policy::Repository& repository, const std::string& name) -> urd::data<kr::policy::Module>;

auto create_module(kr::policy::Repository& repository,
                   const std::string& name,
                   kr::policy::MemoryStateView entry,
                   std::initializer_list<kr::policy::MemoryStateView> memory_states) -> kr::policy::ModuleView;

auto create_program(kr::policy::Repository& repository, kr::policy::ModuleView entry, std::initializer_list<kr::policy::ModuleView> modules)
    -> kr::policy::ProgramView;

auto create_top_concept(kr::description_logic::Repository& repository) -> kr::description_logic::ConstructorView<kr::description_logic::ConceptTag>;

}  // namespace runir::tests

#endif
