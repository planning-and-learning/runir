Layout
======

runir has the layout every library of the chain has
(`brokkr: Layout <https://planning-and-learning.github.io/brokkr/directory_layout.html>`__): its public headers are
under ``include/runir/``, one directory per component, and ``src/``, ``tests/unit/``, ``benchmarks/``,
``python/src/pyrunir/`` and ``python/tests/`` follow them. This page names runir's components, explains the axes that
order the directories of ``kr/``, and shows the directories of its headers and of its Python bindings.

Components
----------

A component is a directory of ``include/runir/`` and, where it is bound, the directory of the same name in
``python/src/pyrunir/``, which is its Python module. runir builds two libraries, ``runir::datasets`` from
``src/datasets/`` and ``runir::kr`` from ``src/kr/``; ``runir::core`` links both.

.. list-table::
   :header-rows: 1
   :widths: 16 26 20 38

   * - Component
     - Headers
     - Python module
     - What it holds
   * - datasets
     - ``include/runir/datasets/``
     - ``pyrunir.datasets``
     - Task classes and their search contexts, state graphs, object graphs, and equivalence graphs: the classes of
       states an equivalence policy finds across tasks.
   * - kr
     - ``include/runir/kr/``
     - ``pyrunir.kr``
     - What the knowledge representations share: the domain and task contexts, the families' tags
       (``declarations.hpp``), the errors, and one header per language that includes it (``dl.hpp``, ``ps.hpp``,
       ``uns.hpp``).
   * - kr/database
     - ``include/runir/kr/database/``
     - ``pyrunir.kr.database``
     - Relations and queries over them: relational algebra, its evaluation, full, bound and incremental, query
       optimization, minimum distances, and stratified Datalog. :doc:`database`, :doc:`incremental-relations`.
   * - kr/dl
     - ``include/runir/kr/dl/``
     - ``pyrunir.kr.dl``
     - The description logic: its constructors (concepts, roles, booleans, numericals, queries) and their repository,
       grammars and CNF grammars over them, and their semantics: denotations and evaluation, in full and
       incrementally.
   * - kr/parser
     - ``include/runir/kr/parser/``
     - not bound
     - What the languages' parsers share: the AST's identifiers, the parser configuration, diagnostics.
   * - kr/ps
     - ``include/runir/kr/ps/``
     - ``pyrunir.kr.ps``
     - Policy sketches and programs: what the policy families share at the root, each family in a directory of its
       own (``base/``, ``ext/``, ``icp/``). :doc:`action-rules`, :doc:`proof-search`, :doc:`concept-policies`.
   * - kr/uns
     - ``include/runir/kr/uns/``
     - ``pyrunir.kr.uns``
     - Unsolvability classifiers over states: a DNF over literals of boolean features, evaluated on a state.

Beside the components, ``include/runir/`` has two headers: ``runir.hpp`` includes everything, and ``formatter.hpp``
what every ``fmt::formatter`` of runir shares (a record takes no format spec); the formatters themselves are declared
in each component's ``formatter.hpp`` and defined in the library.

Axes of kr
----------

Four axes order the directories of ``kr/``. Each is a template argument in the code and, where it has one, a
directory.

**The policy family is a directory.** A family is a kind of generalized policy, a tag in ``kr/declarations.hpp``:
``BaseFamilyTag`` (sketches of rules over features), ``ExtFamilyTag`` (programs of modules with choose, call, load
and backtrack rules), ``IcpFamilyTag`` (indexical concept policies) and ``UnsFamilyTag`` (unsolvability classifiers).
The policy families are under ``ps/`` (``ps/base/``, ``ps/ext/``, ``ps/icp/``); ext and icp are the program families
(``ProgramFamilyTag``), whose modules run over memory states. The unsolvability family is a component of its own,
``uns/``. What is written once for every family (a template over ``Family``: features, rule variants, memory states,
module symbols, the repository base, the proof graph of a program) is at the root of ``ps/``; a family names its own
types by specializing ``FamilyTypes`` in its ``declarations.hpp``.

**The feature language is a directory inside a family.** A family's records are written for any feature language;
a feature holds a concrete feature, which today is always a description-logic one. ``dl/`` inside a family
(``ps/base/dl/``, ``ps/ext/dl/``, ``ps/icp/dl/``, ``uns/dl/``) holds what is the family's with DL features: its parser
(``ast/``, ``parser/``), its factory, its structural termination, the formatter of their results. ``ps/dl/`` holds what
the ps families share over DL features: the concrete features, conditions and effects, and their evaluation in a
transition.

**The constructor family is a directory of dl.** The description logic's constructor records are written once, a
template over a constructor family ``F``, and each of three families has a directory and a repository of its own:
``SemanticFamily`` (``dl/``: operands are constructors), ``GrammarFamily`` (``dl/grammar/``: operands are grammar
symbols, a non-terminal or a constructor) and ``CnfGrammarFamily`` (``dl/cnf_grammar/``: operands are non-terminals).
Their repositories share a base in ``dl/detail/``. A constructor family is not a policy family.

**Syntax and semantics are directories.** Records are at a component's root (``dl/``) or in ``syntax/``
(``database/syntax/``), what they mean is in ``semantics/``. Inside ``semantics/``, full evaluation is at the root,
``incremental/`` maintains results while the state changes, and ``bound/`` evaluates a query with some of its columns
given; ``translations/`` translates between languages (``dl/translations/``: a DL expression into a query).

The task kind of tyr (``tyr::GroundTag``, ``tyr::LiftedTag``) is no directory: what depends on it
(``TaskContext<Kind>``, the execution repositories, the executors) is a template over ``Kind``, instantiated per kind
in the library, and in Python the kind is a prefix of the class name (``GroundTaskContext``,
``LiftedExecutionRepository``).

A record ``<name>`` is the three files ``<name>_data.hpp``, ``<name>_builder.hpp`` and ``<name>_view.hpp``, side by
side. ``detail/`` (``details/`` in ``database/``) holds what the component's headers use and a user does not.

Headers
-------

.. code-block:: text

   include/runir/
   ├── datasets/                       task classes, state graphs, equivalence graphs
   │   ├── equivalence_policies/       which states are equivalent: identity, graph isomorphism of object graphs
   │   └── object_graph/               the colors of an object graph's objects, by predicate, and their repository
   └── kr/                             the domain and task contexts, the family tags, the errors
       ├── detail/                     a key for a record of any type
       ├── parser/                     the parsers' shared AST, configuration and diagnostics
       ├── database/                   relations and queries
       │   ├── syntax/                 queries: their records, repository and construction
       │   │   └── translations/       relaxations of a query over inputs of which only some are known
       │   ├── semantics/              evaluating plans: the operations, generic join, distances
       │   │   ├── details/
       │   │   ├── bound/              a query evaluated with some of its columns given
       │   │   ├── search/             A* and its search tree, for the minimum distance
       │   │   └── incremental/        results maintained while their inputs change
       │   │       ├── details/
       │   │       ├── bound/
       │   │       └── search/
       │   ├── optimization/           how a query is planned: statistics, and the plan of each root
       │   │   └── details/            normalization, join blocks, DPccp, cardinality estimation and cost
       │   └── datalog/                stratified Datalog over relations, with aggregates, and its evaluator
       │       └── detail/             the compiled program, its strata and tables, the rule executor
       ├── dl/                         the constructors (SemanticFamily) and their repository
       │   ├── detail/                 the base of the three constructor repositories
       │   ├── grammar/                grammars over the constructors (GrammarFamily), and their factory
       │   │   ├── ast/
       │   │   └── parser/             the full DL syntax
       │   ├── cnf_grammar/            CNF grammars (CnfGrammarFamily): translated from a grammar, generating features
       │   ├── semantics/              denotations and their repository, evaluation in full
       │   │   ├── detail/
       │   │   ├── distance/           the edges of one n_distance
       │   │   ├── heuristics/         a pattern database per vertex column, for n_distance
       │   │   └── incremental/        evaluation by deltas: the graph of prepared feature nodes
       │   │       └── detail/
       │   │           └── evaluators/ one evaluator per kind of constructor
       │   └── translations/           a DL expression as a yggdrasil query
       ├── ps/                         what the families share: features, rule variants, memory states, proof graphs
       │   ├── detail/                 the search space: the plan replayed from the initial node
       │   ├── dl/                     the concrete DL features, conditions and effects
       │   ├── base/                   the base family: sketches of rules, their executor
       │   │   ├── detail/             the proof search, its nodes, the rule evaluators
       │   │   │   └── rule_evaluation/
       │   │   └── dl/                 with DL features: parser, sketch factory, structural termination
       │   │       ├── ast/
       │   │       └── parser/
       │   ├── ext/                    the ext family: modules, programs, their executions and executor
       │   │   ├── detail/             the proof search, its nodes, paths and storage, the rule evaluators
       │   │   │   └── rule_evaluation/ one per rule kind: action, backtrack, call, choose, do, load, sketch
       │   │   └── dl/                 with DL features: parser, module factory, structural termination
       │   │       ├── ast/
       │   │       └── parser/
       │   └── icp/                    the icp family: modules, programs, histories, reset pairs, its executor
       │       ├── detail/
       │       │   └── rule_evaluation/ crule, load, and their workspace
       │       └── dl/                 with DL features: parser
       │           ├── ast/
       │           └── parser/
       └── uns/                        the unsolvability family: classifiers and their evaluation
           └── dl/                     with DL features: parser, classifier factory
               ├── ast/
               └── parser/

A family's directory has the same parts in each family: its records (``rule_*``, ``sketch_*`` in base; ``module_*``,
``program_*``, ``execution_*`` in ext and icp), its ``repository.hpp``, ``canonicalization.hpp``,
``syntactic_complexity.hpp`` and ``formatter.hpp``, its executor and successor expander, ``detail/`` for the proof
search and the evaluation of its rules, and ``dl/`` for what needs its features to be DL ones.

Python
------

A directory with an ``__init__.py`` is the module of its path: ``python/src/pyrunir/kr/ps/ext/`` is
``pyrunir.kr.ps.ext``. In runir the modules follow the headers, so a module's directory both binds and is imported:
it mirrors a header directory, its ``<name>.cpp`` files bind that directory's headers, ``bindings.hpp`` declares the
binders, and ``module.cpp`` defines the module, calls them, and defines the submodules. ``python/src/module.cpp`` is
the extension's entry point, ``pyrunir/module.cpp`` defines ``datasets`` and ``kr`` in it. A directory that only binds
has no ``__init__.py``: its binders bind into the module above it (``kr/database/syntax/`` into
``pyrunir.kr.database``) or are helpers that modules elsewhere include (``kr/ps/dl/``). A module's stubs are generated
at install; only ``pyrunir/__init__.pyi`` is written by hand.

A header directory that is not in the tree below has no directory of bindings: what is bound of it is bound in the
module of a directory above it (``kr/database/datalog/`` and ``kr/database/semantics/incremental/`` in
``pyrunir.kr.database``), and some are not bound at all (``kr/parser/``, ``datasets/object_graph/``).
``pyrunir.kr.ps.ext.explore`` is documented in :doc:`explore`.

.. code-block:: text

   python/src/pyrunir/                 pyrunir
   ├── datasets/                       pyrunir.datasets
   └── kr/                             pyrunir.kr: the contexts and the errors
       ├── database/                   pyrunir.kr.database: queries, their evaluation and optimization, Datalog
       │   └── syntax/                 binds: one source per query operation
       ├── dl/                         pyrunir.kr.dl
       │   ├── grammar/                pyrunir.kr.dl.grammar
       │   ├── cnf_grammar/            pyrunir.kr.dl.cnf_grammar
       │   └── semantics/              pyrunir.kr.dl.semantics
       ├── ps/                         pyrunir.kr.ps: the proof and termination statuses
       │   ├── dl/                     binds: helpers the families' dl modules include
       │   ├── base/                   pyrunir.kr.ps.base
       │   │   └── dl/                 pyrunir.kr.ps.base.dl
       │   ├── ext/                    pyrunir.kr.ps.ext
       │   │   ├── dl/                 pyrunir.kr.ps.ext.dl
       │   │   └── explore/            pyrunir.kr.ps.ext.explore: Python only, explores an ext program
       │   └── icp/                    pyrunir.kr.ps.icp
       │       └── dl/                 pyrunir.kr.ps.icp.dl
       └── uns/                        pyrunir.kr.uns
           └── dl/                     pyrunir.kr.uns.dl

Sources, tests and benchmarks
-----------------------------

``src/``, ``tests/unit/``, ``benchmarks/`` and ``python/tests/`` have the directories of ``include/runir/``: a source,
a test and a benchmark are in the directory of the header they belong to, a Python test in the directory of the
module it tests.

- A source of one task kind has the kind in its name, not a directory: ``src/kr/ps/ext/program_executor_ground.cpp``
  and ``program_executor_lifted.cpp``, ``src/kr/dl/cnf_grammar/generate_ground.cpp`` and ``generate_lifted.cpp``. A
  repository whose instantiations are many is split into numbered sources (``src/kr/dl/repository_0.cpp`` to
  ``repository_3.cpp``).
- A header that only the sources use is in ``src/``, in the directory of the sources that include it
  (``src/kr/parser/``, ``src/kr/dl/cnf_grammar/generator.hpp``, ``src/datasets/state_graph_fragment.hpp``). So
  ``src/`` has directories the headers lack: ``src/kr/ps/structural_termination/`` (the Sieve, the policy graph and
  its SCC refinement forest, which the families' structural termination share), its counterparts
  ``src/kr/ps/base/dl/structural_termination/`` and ``src/kr/ps/ext/dl/structural_termination/``, and
  ``src/kr/dl/grammar/base/`` (the grammar parser and factory).
- ``tests/support/`` has the fixtures the tests share, ``tests/support/data/`` the inputs and expected outputs by
  component (``tests/support/data/kr/ps/ext/``), and ``tests/support/generators/`` the scripts that write them.
- ``benchmarks/kr/database/`` measures the database: queries, distances and incremental evaluation.
- ``exe/state_graph.cpp`` is a program that prints the state graph of a PDDL task.

Checks
------

brokkr's layout rules decide part of this page (``python -m pybrokkr.rules L1``): a directory under ``tests/unit/``
and ``benchmarks/`` names a component that exists under ``include/runir/`` or ``src/``, and so does a directory of
``python/src/pyrunir/`` that binds (L1.3). A unit test includes a header of its component (L1.5). No check decides
which directory a header belongs to: the axes above do.
