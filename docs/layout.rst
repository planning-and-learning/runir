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
     - What the knowledge representations share: the domain and task contexts (``declarations.hpp``), the errors,
       and one header per language that includes it (``description_logic.hpp``, ``policy.hpp``, ``classifier.hpp``).
   * - kr/datalog
     - ``include/runir/kr/datalog/``
     - ``pyrunir.kr.datalog``
     - Stratified Datalog with aggregates: its programs, their repository and the evaluator, which evaluates them over
       the relational component (:doc:`relational-algebra`); its outputs make a module's heads features
       (:doc:`datalog`).
   * - kr/description_logic
     - ``include/runir/kr/description_logic/``
     - ``pyrunir.kr.description_logic``
     - The description logic: its constructors (concepts, roles, booleans, numericals, queries) and their repository,
       grammars and CNF grammars over them, and their semantics: denotations and evaluation, in full and
       incrementally. ``outputs/`` ties it to the features: its concrete features, their evaluation, optimization
       and parser.
   * - kr/propositional
     - ``include/runir/kr/propositional/``
     - (in ``pyrunir.kr.description_logic``)
     - Propositional logic: truth values, constants, connectives (``b_and``, ``b_or``, ``b_not``), comparisons of truth
       values and nullary atoms. Its constructors are Boolean constructors of the description logic's family, evaluated
       in its incremental graph.
   * - kr/arithmetic
     - ``include/runir/kr/arithmetic/``
     - (in ``pyrunir.kr.description_logic``)
     - Arithmetic: numerical constants, ``n_add`` to ``n_max`` and numerical comparisons (an arithmetic atom is a
       proposition). Constructors of the description logic's family.
   * - kr/measures
     - ``include/runir/kr/measures/``
     - ``pyrunir.kr.measures``
     - Measures of a relation feature of any language: ``b_nonempty`` and ``n_count``. ``outputs/`` makes them
       features: a measure feature holds the relation feature it measures.
   * - kr/indexicals
     - ``include/runir/kr/indexicals/``
     - ``pyrunir.kr.indexicals``
     - A module's registers and call arguments. ``outputs/`` makes them features: an indexical feature is a register
       or an argument, whose value the execution state supplies.
   * - kr/features
     - ``include/runir/kr/features/``
     - ``pyrunir.kr.features``
     - The features of the policy language and the classifiers: a feature of a category holds a concrete feature of
       one feature language (``indexicals/outputs/``, ``description_logic/outputs/``, ``datalog/outputs/``,
       ``measures/outputs/``), its
       evaluation, complexity,
       formatter and the registers it reads. Records of the policy repository.
   * - kr/relational
     - ``include/runir/kr/relational/``
     - ``pyrunir.kr.relational``
     - Relations and queries over them: relational algebra, its evaluation, full, bound and incremental, query
       optimization, minimum distances by A*. :doc:`relational-algebra`, :doc:`incremental-relations`.
   * - kr/policy
     - ``include/runir/kr/policy/``
     - ``pyrunir.kr.policy``
     - The policy language: conditions and effects over features, modules, programs, their rules and executions, the
       executor, and its repository, over the domain's features repository. :doc:`action-rules`, :doc:`proof-search`,
       :doc:`concept-policies`.
   * - kr/classifier
     - ``include/runir/kr/classifier/``
     - ``pyrunir.kr.classifier``
     - Classifiers over states: a DNF over literals of boolean features, evaluated on a state. Their repository
       (``classifier::Repository``) nests the features repository, which ``DomainContext`` shares with the policy
       repository (``features_repository``, ``policy_repository``, ``classifier_repository``).

Beside the components, ``include/runir/`` has ``runir.hpp``, which includes everything. A record's ``fmt::formatter``
is declared in its view header over its own repository and defined in the component's ``src/.../formatter.cpp``;
records compose only through ``{}``. A component's ``formatter.hpp`` holds its alternate written forms (a
``std::pair`` of a view and a formatting tag) and the formatters of types that are not records.

Axes of kr
----------

Three axes order the directories of ``kr/``. Each is a template argument in the code and, where it has one, a
directory.

**A feature language is a component with inputs and outputs.** ``features/`` combines the feature languages: a
feature holds a concrete feature of one language in ``FeatureLanguages`` (``features/declarations.hpp``), and what a
feature does (evaluate, its complexity, its formatter, whether it reads a register) visits its concrete feature. A
language's ``outputs/`` go from the language to the features, with the same names in every language:
``outputs/declarations.hpp`` (``Categories``, the concept ``OutputCategory``, ``ConcreteFeature<Category>``,
``RecordTypes``), ``outputs/syntax/feature_view.hpp`` (``for_each_input``, ``syntactic_complexity``, the formatter: the expression as
written), ``outputs/semantics/evaluation.hpp``
(``evaluate``, ``change``, ``Evaluation<Kind, Mode>``) and, in ``src/``, ``outputs/syntax/ast_builder.cpp``. Its
``inputs/`` go from the features to the language: an input record ``<language>::inputs::Input`` names the feature it
reads (``feature()``, ``identifier()``), and ``bound`` and ``bind_input`` hand that feature's value and change to the
language, in the store of its context; an input prints as its feature (``std::pair { feature, features::ExpressionFormatting {} }``: a named feature by its symbol, an anonymous one as its expression). The hub binds a concrete
feature's unbound inputs before it evaluates the concrete feature; each language evaluates lazily, once per state, with
the bookkeeping of ``features/semantics/evaluation_state.hpp`` (a state per kind of context, a ``Stamp`` per evaluated
thing, a ``ScalarSlot`` per Boolean or numerical feature). Indexicals have no inputs. The languages do not know each
other; ``features/languages.hpp`` names them, and ``features/languages_syntax.hpp`` and
``features/languages_semantics.hpp`` include their headers for the hub; ``policy/`` and
``classifier/`` know only ``features/``: conditions, effects, the module and program parser (``syntax/ast/`` and
``syntax/parser.hpp``; the Spirit X3 grammars are in ``src/``), the module factory and the structural termination are
in ``policy/``, the classifier parser and factory in ``classifier/``.

**The constructor family is a directory of description_logic.** The description logic's constructor records are written once, a
template over a constructor family ``F``, and each of three families has a directory and a repository of its own:
``SemanticFamily`` (``description_logic/syntax/``: operands are constructors), ``GrammarFamily`` (``description_logic/syntax/grammar/``: operands
are grammar symbols, a non-terminal or a constructor) and ``CnfGrammarFamily`` (``description_logic/syntax/cnf_grammar/``: operands
are non-terminals). Their repositories share a base in ``description_logic/syntax/repository_detail.hpp``.

**Syntax and semantics are directories.** A component's ``declarations.hpp`` (and its out-of-line instantiation list,
``declarations_instantiations.hpp``) is the only header at its root. Its records, their repository, construction,
canonicalization, formatter and parser are in ``syntax/``; what they mean is in ``semantics/``; rewrites of the syntax
driven by statistics of evaluation are in ``optimization/``; ``policy/analysis/`` analyzes programs without executing
them (structural termination). Inside ``semantics/``, full evaluation is at the root, ``incremental/`` maintains
results while the state changes, and ``bound/`` evaluates a query with some of its columns given; ``translations/``
translates between languages (``description_logic/translations/``: a DL expression into a query). A language's
``outputs/`` (``description_logic/outputs/``) has the same directories.

The task kind of tyr (``tyr::GroundTag``, ``tyr::LiftedTag``) is no directory: what depends on it
(``TaskContext<Kind>``, the execution repositories, the executors) is a template over ``Kind``, instantiated per kind
in the library, and in Python the kind is a prefix of the class name (``GroundTaskContext``,
``LiftedExecutionRepository``).

A record ``<name>`` is the three files ``<name>_data.hpp``, ``<name>_builder.hpp`` and ``<name>_view.hpp``, side by
side. What a header's public names are built from and a user does not name is in ``<name>_detail.hpp`` beside that
``<name>.hpp``, its instantiated definitions in ``<name>_impl.hpp``; what only the library's sources use is in ``src/``
(the Datalog evaluator's program, strata and tables, the query optimizer's steps, the parsers' grammars).

Headers
-------

.. code-block:: text

   include/runir/
   ├── datasets/                       task classes, state graphs, equivalence graphs
   │   ├── equivalence_policies/       which states are equivalent: identity, graph isomorphism of object graphs
   │   └── object_graph/               the colors of an object graph's objects, by predicate, and their repository
   └── kr/                             the domain and task contexts, the errors
       ├── datalog/                    stratified Datalog (with aggregates)
       │   ├── syntax/                 programs and their repository
       │   ├── semantics/              the evaluator
       │   ├── inputs/                the relation features a program's input slots read
       │   └── outputs/               a module's programs, their heads as features, and their evaluation
       ├── description_logic/          the description logic
       │   ├── syntax/                 the constructors (SemanticFamily) and their repository
       │   │   ├── grammar/            grammars over the constructors (GrammarFamily), and their factory
       │   │   │   └── ast/            the full DL syntax
       │   │   └── cnf_grammar/        CNF grammars (CnfGrammarFamily): translated from a grammar, generating features
       │   ├── semantics/              evaluation in full
       │   │   └── incremental/        evaluation by deltas: the graph of prepared feature nodes
       │   ├── optimization/           the queries of a constructor, replanned
       │   ├── translations/           a DL expression as a yggdrasil query
       │   ├── inputs/                concept and role inputs, bound to relation features
       │   └── outputs/               DL features
       │       ├── syntax/             concrete features, the parser of DL feature expressions
       │       ├── semantics/          their evaluation
       │       └── optimization/       their queries, replanned
       ├── propositional/              truth values, connectives, comparisons of truth values (DL family constructors)
       │   ├── syntax/                 their records
       │   ├── semantics/              the connectives
       │   ├── inputs/                Boolean inputs, bound to features
       │   └── outputs/               propositional features and their evaluation
       ├── arithmetic/                 numerical constants, operations, comparisons (DL family constructors)
       │   ├── syntax/
       │   ├── semantics/              the operations and comparisons
       │   ├── inputs/                numerical inputs, bound to features
       │   └── outputs/               arithmetic features and their evaluation
       ├── measures/                   b_nonempty, n_count of relation features
       │   ├── inputs/                the relation feature a measure reads
       │   └── outputs/               measure features and their evaluation
       ├── features/                   features over the feature languages
       │   ├── syntax/                 their records, complexity, formatter and the registers they read
       │   └── semantics/              their evaluation, and the value repository of values kept beyond it
       ├── indexicals/                 registers and call arguments
       │   ├── syntax/                 their records
       │   └── outputs/               indexical features and their evaluation
       ├── relational/                 relations and queries
       │   ├── syntax/                 queries: their records, repository and construction
       │   │   └── translations/       relaxations of a query over inputs of which only some are known
       │   ├── semantics/              evaluating plans: the operations, generic join, distances
       │   │   ├── bound/              a query evaluated with some of its columns given
       │   │   ├── search/             A* and its search tree, for the minimum distance
       │   │   └── incremental/        results maintained while their inputs change
       │   │       ├── bound/
       │   │       └── search/
       │   ├── optimization/           how a query is planned: statistics, and the plan of each root
       │   ├── expression/             relational expressions over features (q_*): records, repository, parser
       │   ├── inputs/                the features a q_input leaf reads
       │   └── outputs/               relational features, their evaluation and optimization
       ├── policy/                     the policy language
       │   ├── syntax/                 rule variants, memory states, modules, programs, the repository, the parser
       │   │   └── ast/                the module and program syntax tree
       │   ├── semantics/              executions and the executor, the successor expander, proof graphs, the transition
       │   │                           context
       │   ├── optimization/           records rewritten bottom-up (replanning a feature's queries)
       │   └── analysis/               structural termination
       └── classifier/                 classifiers and their repository
           ├── syntax/                 records, parser and factory
           │   └── ast/
           └── semantics/              their evaluation on a state

``policy/syntax/`` has its records (``condition_*``, ``effect_*``, ``rule_*``, ``module_*``, ``program_*``), its
``repository.hpp``, ``canonicalization.hpp``, ``syntactic_complexity.hpp`` and ``formatter.hpp``;
``policy/semantics/`` the execution records (``execution_*``), the executor and the successor expander
(``program_executor_detail.hpp``: the proof search; ``successor_expander_detail.hpp``: the evaluation of its rules).

Python
------

A directory with an ``__init__.py`` is the module of its path: ``python/src/pyrunir/kr/policy/`` is
``pyrunir.kr.policy``. In runir the modules follow the headers, so a module's directory both binds and is imported:
it mirrors a header directory, its ``<name>.cpp`` files bind that directory's headers, ``bindings.hpp`` declares the
binders, and ``module.cpp`` defines the module, calls them, and defines the submodules. ``python/src/module.cpp`` is
the extension's entry point, ``pyrunir/module.cpp`` defines ``datasets`` and ``kr`` in it. A directory that only binds
has no ``__init__.py``: its binders bind into the module above it (``kr/relational/syntax/`` into
``pyrunir.kr.relational``) or are helpers that modules elsewhere include (``kr/description_logic/outputs/optimization_bindings.hpp``). A module's
stubs are generated at install; only ``pyrunir/__init__.pyi`` is written by hand.

A header directory that is not in the tree below has no directory of bindings: what is bound of it is bound in the
module of a directory above it (``kr/relational/semantics/incremental/`` in
``pyrunir.kr.relational``), and some are not bound at all (``datasets/object_graph/``).
``pyrunir.kr.policy.explore`` is documented in :doc:`explore`.

.. code-block:: text

   python/src/pyrunir/                 pyrunir
   ├── datasets/                       pyrunir.datasets
   └── kr/                             pyrunir.kr: the contexts and the errors
       ├── datalog/                    pyrunir.kr.datalog: Datalog programs and their evaluator
       │   └── outputs/               pyrunir.kr.datalog.outputs: the Datalog features and their programs
       ├── description_logic/          pyrunir.kr.description_logic
       │   ├── grammar/                pyrunir.kr.description_logic.grammar
       │   ├── cnf_grammar/            pyrunir.kr.description_logic.cnf_grammar
       │   ├── semantics/              pyrunir.kr.description_logic.semantics
       │   └── outputs/               pyrunir.kr.description_logic.outputs: the DL features, their optimization and parser
       ├── features/                   pyrunir.kr.features
       ├── measures/                   pyrunir.kr.measures
       │   └── outputs/               pyrunir.kr.measures.outputs: the measure features
       ├── indexicals/                 pyrunir.kr.indexicals: registers and call arguments
       │   └── outputs/               pyrunir.kr.indexicals.outputs: the indexical features
       ├── relational/                 pyrunir.kr.relational: queries, their evaluation and optimization
       │   └── syntax/                 binds: one source per query operation
       ├── policy/                     pyrunir.kr.policy, with the proof and termination statuses
       │   └── explore/                pyrunir.kr.policy.explore: Python only, explores a program
       └── classifier/                 pyrunir.kr.classifier

Sources, tests and benchmarks
-----------------------------

``src/``, ``tests/unit/``, ``benchmarks/`` and ``python/tests/`` have the directories of ``include/runir/``: a source,
a test and a benchmark are in the directory of the header they belong to, a Python test in the directory of the
module it tests.

- A source of one task kind has the kind in its name, not a directory: ``src/kr/policy/semantics/program_executor_ground.cpp``
  and ``program_executor_lifted.cpp``, ``src/kr/description_logic/syntax/cnf_grammar/generate_ground.cpp`` and ``generate_lifted.cpp``. A
  repository whose instantiations are many is split into numbered sources (``src/kr/description_logic/syntax/repository_0.cpp`` to
  ``repository_3.cpp``).
- A header that only the sources use is in ``src/``, in the directory of the sources that include it
  (``src/kr/features/syntax/resolution.hpp``, ``src/kr/policy/syntax/observations.hpp``, ``src/datasets/state_graph_fragment.hpp``). So
  ``src/`` has directories the headers lack: ``src/kr/policy/analysis/structural_termination/`` (the Sieve, the policy graph and
  its SCC refinement forest, and the analysis of a module's records), and
  ``src/kr/description_logic/syntax/grammar/base/`` (the grammar parser and factory).
- ``tests/support/`` has the fixtures the tests share, ``tests/support/data/`` the inputs and expected outputs by
  component (``tests/support/data/kr/policy/``), and ``tests/support/generators/`` the scripts that write them.
- ``benchmarks/kr/relational/semantics/`` measures the relational component: queries, distances and incremental evaluation.
- ``exe/state_graph.cpp`` is a program that prints the state graph of a PDDL task.

Checks
------

brokkr's layout rules decide part of this page (``python -m pybrokkr.rules L1``): a directory under ``tests/unit/``
and ``benchmarks/`` names a component that exists under ``include/runir/`` or ``src/``, and so does a directory of
``python/src/pyrunir/`` that binds (L1.3). A unit test includes a header of its component (L1.5). No check decides
which directory a header belongs to: the axes above do.
