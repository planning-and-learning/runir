Layout
======

The source tree, the headers and the checks.

Components
----------

``kr/features`` is the hub; every feature language is a component of its own (``kr/<language>``), with the parts of
:doc:`/features/features-inputs-outputs`; ``kr/policy`` and ``kr/classifier`` read features only through the hub.

Language layout
---------------

.. code-block:: text

   kr/<language>/
     declarations.hpp
     syntax/       repository, records, ast/, parser/
     semantics/    the language's own algorithms
     inputs/       syntax/ (Input<C>), semantics/ (binding)
     outputs/      declarations.hpp, syntax/ (ConcreteFeature<C>), semantics/ (Unit, initialize, update)

Build cost
----------

runir keeps gaining feature languages, so its compile time and compile memory must not grow with their number. Every
language is an independent component: the compiler processes it together with the hub (``kr/features``) and the
libraries below (ygg, urd, tyr, the relational engine in ``kr/relational/semantics``), never with another language.
Adding a language adds its own translation units; it makes no existing one larger, apart from the hub's assembly
lists.

What keeps the languages apart:

- **Records name features by index.** An input stores the index of the feature bound to it
  (``features::InputIdentifier<C>``) as plain data, so no record type refers to another language's types and the
  repositories do not form a type cycle. Each language has its own repository, holding its expressions, inputs and
  concrete features, instantiated in its own source (``src/kr/<language>/syntax/repository.cpp``);
  ``features::Repository`` holds only ``Feature<C>`` and nests them.
- **The hub drives, languages never call back.** The hub binds a feature's inputs before it reads the feature's unit
  (:doc:`/evaluation/joint-evaluation`); a language reads its inputs from the context and never calls into the hub's
  evaluation or into another language. There is no type erasure in between.
- **A language's evaluation is compiled once, in its own source.** Its ``outputs/semantics/evaluation.hpp`` declares
  the instantiations ``extern`` (per task kind and category); ``src/kr/<language>/outputs/semantics/
  evaluation_instantiations.cpp`` defines them. No other translation unit instantiates a language's algorithms.

What grows with the number of languages is the assembly in the hub: the language list (``features/languages.hpp``),
the variants of ``features::Feature<C>``, ``LanguageUnits``, and the sources that include
``features/languages_syntax.hpp`` or ``languages_semantics.hpp`` (the features repository, the evaluator, the parser,
the Python module). They see each language's declarations, a constant amount per language, and none of its algorithms.

A change that makes a language include another language, or the hub instantiate a language's algorithms, breaks this
goal.

Python
------

Checks
------
