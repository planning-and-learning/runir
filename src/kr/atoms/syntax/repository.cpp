// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/atoms/syntax/construction.hpp"
#include "runir/kr/atoms/syntax/repository.hpp"

#include "runir/kr/atoms/syntax/repository_instantiations.hpp"

#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::atoms::Repository, 6)
YGG_FORMALISM_BUILDER(, runir::kr::atoms::Builder, 6)
YGG_FORMALISM_INTERNING(, runir::kr::atoms::Builder, 0, 6)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::atoms::Builder, 0, 6)

URD_OUT_OF_LINE(runir::kr::atoms::Repository, 6)
