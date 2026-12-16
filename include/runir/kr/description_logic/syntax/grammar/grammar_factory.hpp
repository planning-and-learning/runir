// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_GRAMMAR_FACTORY_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_GRAMMAR_FACTORY_HPP_

#include "runir/kr/description_logic/syntax/grammar/declarations.hpp"

#include <cstdint>
#include <string>
#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr::description_logic::grammar
{

enum class GrammarSpecification : std::uint8_t
{
    FRANCE_ET_AL_AAAI2021,
};

class GrammarFactory
{
public:
    static GrammarView create(GrammarSpecification specification, tyr::formalism::DomainView domain, Repository& repository);

    static std::string create_description(GrammarSpecification specification, tyr::formalism::DomainView domain);

    static GrammarView create_france_et_al_aaai2021(tyr::formalism::DomainView domain, Repository& repository);

    static std::string create_france_et_al_aaai2021_description(tyr::formalism::DomainView domain);
};

}  // namespace runir::kr::description_logic::grammar

#endif
