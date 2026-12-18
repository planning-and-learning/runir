Joint evaluation
================

``features::Evaluator<Kind, Mode>`` evaluates features of every language together: it holds one set of units per
language. ``Kind`` is the task's kind (ground or lifted), not a kind of context; ``Mode`` is Full or Delta.

An evaluator belongs to one task: its contexts' states come from that task's state repository. Its units live as long
as it does, without eviction; they are bounded by the features and subexpressions of the task's feature repository. An
evaluator is single-threaded: a parallel search holds one per thread, and they share no units. Whoever reads features uses it, and only chooses which features to read and in which context:

- **policy execution** holds two evaluators, one for source states and one for target states: a rule compares a
  feature's source and target values (``(decreases f)``), and a unit keeps one value, so both must live at once. A
  rule's contexts are made from the planning states and the running module's scope (arguments and registers); a call
  is a new scope in the source evaluator. Reading the callee's features there makes the caller's values invalid
  (a value lasts until its unit is read in another context), so the caller copies the arguments' values into the
  call's scope (scratch rows and relations the scope owns) before the call; nothing is interned. The caller's units
  update from the scope change when it resumes;
- a **classifier** makes a context from the planning state and an empty scope, and reads its root Boolean feature;
- a **single expression** or **Python** reads one feature, in Full mode.

``features`` knows no kinds of context: which evaluator reads which states is the reader's choice. Each evaluator's
units then see regular sequences of contexts, so their changes mostly start where their readers' last context was.

Functions
---------

.. code-block:: cpp

   template<typename Kind, typename Mode> class Evaluator;     // owns features::Units<L> per language
   features::Context Evaluator::make_context(State state);     // an empty scope (a classifier's)
   features::Context Evaluator::make_context(State state, ValueRowView arguments, ValueRowView registers);
   Value<C> features::evaluate(Feature<C> feature, features::Context& context);
   const incremental::Delta<C>* features::change(Feature<C> feature, features::Context& context);

``evaluate`` reads the feature's unit in the context and returns its value. ``change`` reads it and returns its change,
from the context the unit was last evaluated in, or null where the unit was initialized.

Python binds the same surface in ``pyrunir.kr.features``: ``GroundEvaluator`` and ``LiftedEvaluator`` (Full mode),
``GroundDeltaEvaluator`` and ``LiftedDeltaEvaluator``, their ``make_context``, ``evaluate`` and ``change`` (a
relation's delta, whether a Boolean or a number changed, or ``None``).

Order across languages
----------------------

The hub binds a feature's inputs before reading its unit, reading the features bound to them first, so features are
evaluated in the order they depend on each other, across languages. A cycle across languages is rejected when parsing.
