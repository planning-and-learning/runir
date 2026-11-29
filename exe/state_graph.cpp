// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <argparse/argparse.hpp>
#include <cstddef>
#include <exception>
#include <fmt/format.h>
#include <iostream>
#include <loki/loki.hpp>
#include <runir/datasets/formatter.hpp>
#include <runir/datasets/state_graph.hpp>
#include <stdexcept>
#include <string>
#include <tyr/formalism/planning/parser.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <utility>
#include <yggdrasil/execution/onetbb.hpp>

namespace
{

template<tyr::TaskKind Kind>
void print_state_graph(tyr::planning::TaskPtr<Kind> task, ygg::ExecutionContextPtr execution_context)
{
    auto context = runir::datasets::TaskSearchContext<Kind>::create(std::move(task), std::move(execution_context));
    const auto graph = runir::datasets::generate_state_graph(*context);
    fmt::print("{}", *graph);
}

int run(int argc, char** argv)
{
    auto program = argparse::ArgumentParser("Generate a planning task state graph in Graphviz DOT format.");
    program.add_argument("-D", "--domain-filepath").required().help("The path to the PDDL domain file.");
    program.add_argument("-P", "--problem-filepath").required().help("The path to the PDDL problem file.");
    program.add_argument("-N", "--num-datalog-threads")
        .default_value(static_cast<std::size_t>(1))
        .scan<'u', std::size_t>()
        .help("The number of Datalog threads.");
    program.add_argument("-G", "--instantiate-ground-task")
        .default_value(false)
        .implicit_value(true)
        .help("Instantiate the task first and generate the ground state graph.");
    program.add_argument("--disable-invariant-synthesis")
        .default_value(false)
        .implicit_value(true)
        .help("Disable invariant synthesis during ground task instantiation.");

    try
    {
        program.parse_args(argc, argv);
    }
    catch (const std::runtime_error& err)
    {
        std::cerr << err.what() << "\n";
        std::cerr << program;
        return 1;
    }

    const auto domain_filepath = program.get<std::string>("--domain-filepath");
    const auto problem_filepath = program.get<std::string>("--problem-filepath");
    const auto num_datalog_threads = program.get<std::size_t>("--num-datalog-threads");
    const auto instantiate_ground_task = program.get<bool>("--instantiate-ground-task");
    const auto disable_invariant_synthesis = program.get<bool>("--disable-invariant-synthesis");

    auto parser_options = loki::semantic::ParserOptions();
    auto parser = tyr::formalism::Parser(domain_filepath, parser_options);
    auto lifted_task = tyr::planning::Task<tyr::LiftedTag>::create(parser.parse_task(problem_filepath));
    auto execution_context = ygg::ExecutionContext::create(num_datalog_threads);

    if (!instantiate_ground_task)
    {
        print_state_graph(lifted_task, execution_context);
        return 0;
    }

    auto options = tyr::planning::GroundTaskInstantiationOptions();
    options.disable_invariant_synthesis = disable_invariant_synthesis;
    auto result = lifted_task->instantiate_ground_task(*execution_context, options);

    if (result.status == tyr::planning::GroundTaskInstantiationStatus::PROVEN_UNSOLVABLE)
    {
        std::cerr << "Task was proven unsolvable during ground task instantiation.\n";
        return 2;
    }

    print_state_graph(result.task, execution_context);
    return 0;
}

}  // namespace

int main(int argc, char** argv)
{
    try
    {
        return run(argc, argv);
    }
    catch (const std::exception& err)
    {
        std::cerr << err.what() << "\n";
    }
    catch (...)
    {
        std::cerr << "Unknown error.\n";
    }
    return 1;
}
