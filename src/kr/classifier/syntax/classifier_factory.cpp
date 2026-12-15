// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/classifier/syntax/classifier_factory.hpp"

#include "runir/kr/classifier/syntax/classifier_data.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <string>

namespace runir::kr::classifier
{

ClassifierView ClassifierFactory::create_empty(runir::kr::policy::Repository& repository)
{
    auto builder = runir::kr::policy::Builder {};
    auto data = runir::kr::policy::checkout<runir::kr::classifier::Classifier>(builder);
    data->symbol = "c0";
    return repository.insert(*data, builder).first;
}

std::string ClassifierFactory::create_empty_description()
{
    return R"RUNIR((:classifier
    (:symbol c0)
    (:features)
    (:expression
        (or)
    )
))RUNIR";
}

}  // namespace runir::kr::classifier
