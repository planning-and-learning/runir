// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_CLASSIFIER_FACTORY_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_CLASSIFIER_FACTORY_HPP_

#include "runir/kr/classifier/declarations.hpp"

#include <string>

namespace runir::kr::classifier
{

class ClassifierFactory
{
public:
    static ClassifierView create_empty(runir::kr::policy::Repository& repository);

    static std::string create_empty_description();
};

}  // namespace runir::kr::classifier

#endif
