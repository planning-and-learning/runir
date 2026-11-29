// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_PS_PROGRAM_BINDINGS_HPP_
#define PYRUNIR_KR_PS_PROGRAM_BINDINGS_HPP_

#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/kr/ps/base/conversions.hpp"
#include "pyrunir/kr/ps/ext/conversions.hpp"
#include "pyrunir/kr/ps/icp/conversions.hpp"
#include "pyrunir/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <memory>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/variant.h>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/ps/formatter.hpp>
#include <runir/kr/ps/memory_state_data.hpp>
#include <runir/kr/ps/memory_state_view.hpp>
#include <runir/kr/ps/module_symbol_data.hpp>
#include <runir/kr/ps/module_symbol_view.hpp>
#include <runir/kr/ps/repository.hpp>
#include <runir/kr/ps/rule_variant_data.hpp>
#include <runir/kr/ps/rule_variant_view.hpp>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

/// Bindings every policy family (base, ext, icp) or program family (ext, icp) shares; each family's module calls them
/// with its own repository binding.
namespace runir::kr::python
{

namespace nb = nanobind;

template<runir::kr::ps::FamilyRepository Repository>
void bind_repository(nb::module_& /*m*/, nb::class_<Repository>& repository)
{
    using namespace nb::literals;
    repository
        .def(nb::new_([](runir::kr::dl::ConstructorRepositoryPtr dl_repository) { return std::make_shared<Repository>(std::move(dl_repository)); }),
             "dl_repository"_a)
        .def("clear", &Repository::clear)
        .def("layer", &Repository::layer)
        .def(
            "get_dl_repository",
            [](Repository& self) -> auto& { return self.template get<runir::kr::dl::ConstructorRepository>(); },
            nb::rv_policy::reference_internal);
}

/// The memory states, module symbols and rule variants of a program family (ext, icp): bind_record of each, and its
/// insertion into the family's repository.
template<runir::kr::ps::ProgramFamilyTag Family>
void bind_program_records(nb::module_& m, nb::class_<runir::kr::ps::Repository<Family>>& repository)
{
    using Repository = runir::kr::ps::Repository<Family>;
    boost::mp11::mp_for_each<
        boost::mp11::mp_transform<boost::mp11::mp_identity,
                                  boost::mp11::mp_list<runir::kr::ps::MemoryState<Family>, runir::kr::ps::ModuleSymbol<Family>, runir::kr::ps::Rule<Family>>>>(
        [&]<typename T>(boost::mp11::mp_identity<T> /*kind*/)
        {
            urd::python::bind_record<T, Repository>(m);
            ygg::bind_insert<T>(repository);
        });
}

}  // namespace runir::kr::python

#endif
