// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_TESTS_UNIT_KR_PS_EXT_MODULE_FIXTURES_HPP_
#define RUNIR_TESTS_UNIT_KR_PS_EXT_MODULE_FIXTURES_HPP_

#include <initializer_list>
#include <runir/kr/ps/ext/declarations.hpp>
#include <string>
#include <string_view>

namespace runir::tests
{

auto formatter_fragment(std::string_view name) -> std::string;

auto create_memory_state(kr::ps::ext::Repository& repository, const std::string& name) -> kr::ps::ext::MemoryStateView;

auto make_module_data(kr::ps::ext::Repository& repository, const std::string& name) -> urd::data<kr::ps::ext::Module>;

auto create_module(kr::ps::ext::Repository& repository,
                   const std::string& name,
                   kr::ps::ext::MemoryStateView entry,
                   std::initializer_list<kr::ps::ext::MemoryStateView> memory_states) -> kr::ps::ext::ModuleView;

auto create_program(kr::ps::ext::Repository& repository, kr::ps::ext::ModuleView entry, std::initializer_list<kr::ps::ext::ModuleView> modules)
    -> kr::ps::ext::ProgramView;

auto create_top_concept(kr::dl::ConstructorRepository& repository) -> kr::dl::ConstructorView<kr::dl::ConceptTag>;

}  // namespace runir::tests

#endif
