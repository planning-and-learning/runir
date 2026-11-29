// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_TASK_CLASS_HPP_
#define RUNIR_DATASETS_TASK_CLASS_HPP_

#include <concepts>
#include <memory>
#include <tuple>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/axioms/axiom_evaluator.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/ground/successor_generator.hpp>
#include <tyr/planning/successors/lifted/successor_generator.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/execution/declarations.hpp>

namespace runir::datasets
{

template<tyr::TaskKind Kind>
struct TaskClass : urd::compared_by_identity<TaskClass<Kind>>
{
    urd::Store<urd::sequence<tyr::planning::TaskPtr<Kind>>> tasks;

    TaskClass() = default;

    explicit TaskClass(urd::Store<urd::sequence<tyr::planning::TaskPtr<Kind>>> tasks_) : tasks(std::move(tasks_)) {}

    static constexpr auto cista_members() noexcept { return urd::Members<&TaskClass::tasks> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&TaskClass::tasks> {}; }
};

template<tyr::TaskKind Kind>
struct TaskSearchContext
{
    tyr::planning::TaskPtr<Kind> task;
    ygg::ExecutionContextPtr execution_context;
    tyr::planning::AxiomEvaluatorPtr<Kind> axiom_evaluator;
    tyr::planning::StateRepositoryPtr<Kind> state_repository;
    tyr::planning::SuccessorGeneratorPtr<Kind> successor_generator;
    /// The scratch through which a borrowed action binding is interned: reused, so that interning one allocates nothing
    /// once it is warm.
    tyr::formalism::Builder builder;

    TaskSearchContext(const TaskSearchContext&) = delete;
    TaskSearchContext& operator=(const TaskSearchContext&) = delete;
    TaskSearchContext(TaskSearchContext&&) = delete;
    TaskSearchContext& operator=(TaskSearchContext&&) = delete;
    ~TaskSearchContext() = default;

    static std::shared_ptr<TaskSearchContext> create() { return std::shared_ptr<TaskSearchContext>(new TaskSearchContext()); }

    static std::shared_ptr<TaskSearchContext> create(tyr::planning::TaskPtr<Kind> task, ygg::ExecutionContextPtr execution_context)
    { return std::shared_ptr<TaskSearchContext>(new TaskSearchContext(std::move(task), std::move(execution_context))); }

private:
    TaskSearchContext() = default;

    TaskSearchContext(tyr::planning::TaskPtr<Kind> task_, ygg::ExecutionContextPtr execution_context_) :
        task(std::move(task_)),
        execution_context(std::move(execution_context_)),
        axiom_evaluator(tyr::planning::AxiomEvaluator<Kind>::create(task, execution_context)),
        state_repository(tyr::planning::StateRepository<Kind>::create(task)),
        successor_generator(tyr::planning::SuccessorGenerator<Kind>::create(task, execution_context))
    {
    }
};

template<tyr::TaskKind Kind>
using TaskSearchContextPtr = std::shared_ptr<TaskSearchContext<Kind>>;

template<tyr::TaskKind Kind>
using TaskSearchContextList = urd::Store<urd::sequence<TaskSearchContextPtr<Kind>>>;

template<tyr::TaskKind Kind>
struct TaskClassSearchContexts
{
    TaskSearchContextList<Kind> contexts;

    TaskClassSearchContexts() = default;

    explicit TaskClassSearchContexts(TaskSearchContextList<Kind> contexts_) : contexts(std::move(contexts_)) {}

    TaskClassSearchContexts(const TaskClass<Kind>& task_class, const ygg::ExecutionContextPtr& execution_context)
    {
        contexts.reserve(task_class.tasks.size());
        for (const auto& task : task_class.tasks)
            contexts.push_back(TaskSearchContext<Kind>::create(task, execution_context));
    }
};

}  // namespace runir::datasets

#endif
