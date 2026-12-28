// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_TASK_CLASS_HPP_
#define RUNIR_DATASETS_TASK_CLASS_HPP_

#include <concepts>
#include <memory>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/axioms/axiom_evaluator.hpp>
#include <tyr/planning/handles.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace runir::datasets
{

template<tyr::TaskKind Kind>
struct TaskClass : urd::compared_by_identity<TaskClass<Kind>>
{
    urd::Sequence<tyr::planning::TaskPtr<Kind>> tasks;

    TaskClass() = default;

    explicit TaskClass(urd::Sequence<tyr::planning::TaskPtr<Kind>> tasks_) : tasks(std::move(tasks_)) {}

    static constexpr auto cista_members() noexcept { return urd::Members<&TaskClass::tasks> {}; }

    using identifying_members = urd::Members<&TaskClass::tasks>;
};

/// What searches of a task share. A ground task must be instantiated with disable_goal_relevance: otherwise its states lack the
/// facts that cannot influence the goal, which state graphs, features and policies may read.
template<tyr::TaskKind Kind>
struct TaskSearchContext
{
    /// State graphs and policies label a step by its action alone: a durative action's start and end would look alike.
    static constexpr std::string_view algorithm_name = "TaskSearchContext";
    static constexpr bool handles_temporal = false;

    tyr::planning::TaskPtr<Kind> task;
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

    static std::shared_ptr<TaskSearchContext> create(tyr::planning::TaskPtr<Kind> task)
    { return std::shared_ptr<TaskSearchContext>(new TaskSearchContext(std::move(task))); }

private:
    TaskSearchContext() = default;

    explicit TaskSearchContext(tyr::planning::TaskPtr<Kind> task_) :
        task(tyr::planning::handled<TaskSearchContext, Kind>(std::move(task_))),
        axiom_evaluator(tyr::planning::AxiomEvaluator<Kind>::create(task)),
        state_repository(tyr::planning::StateRepository<Kind>::create(task)),
        successor_generator(tyr::planning::SuccessorGenerator<Kind>::create(task))
    {
    }
};

template<tyr::TaskKind Kind>
using TaskSearchContextPtr = std::shared_ptr<TaskSearchContext<Kind>>;

template<tyr::TaskKind Kind>
using TaskSearchContextList = urd::Sequence<TaskSearchContextPtr<Kind>>;

template<tyr::TaskKind Kind>
struct TaskClassSearchContexts
{
    TaskSearchContextList<Kind> contexts;

    TaskClassSearchContexts() = default;

    explicit TaskClassSearchContexts(TaskSearchContextList<Kind> contexts_) : contexts(std::move(contexts_)) {}

    explicit TaskClassSearchContexts(const TaskClass<Kind>& task_class)
    {
        contexts.reserve(task_class.tasks.size());
        for (const auto& task : task_class.tasks)
            contexts.push_back(TaskSearchContext<Kind>::create(task));
    }
};

}  // namespace runir::datasets

#endif
