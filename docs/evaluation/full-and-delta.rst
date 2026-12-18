Full and delta
==============

Every language evaluates through one loop, which ``features`` implements once. A language provides only its units and
how to initialize and update one.

Contexts
--------

A context is a planning state and a scope: the arguments and registers of the module being run. The state is a view
of either form, registered in the task's state repository or still being built (a successor candidate); neither needs
an index. Two contexts are equal when their states have the same content (``urd::equal_content``) and their argument
and register rows hold the same values; the rows may be scratch, nothing needs to be interned. Rules read their
source and target states, and calls their arguments, through contexts like any other; there are no kinds of context.

Units
-----

A unit is what a language evaluates once per context: a DL constructor, a relational plan, a Datalog program, or the
feature itself. Several features may share a unit (a DL subexpression, a Datalog program with several heads).

A unit records the context it was last evaluated in, and keeps its value and its change from the context before. A
change says which context it starts from.

A **static** unit reads nothing that changes within a task (a relational leaf over a static predicate, a Datalog
program slot over static atoms, a DL constructor over static predicates). Each language decides when it makes the
unit, from the task's static predicates and its inputs. Once evaluated, it is current in every context, and its change
is empty, which is exact: a unit reading it may still be updated.

An input is static exactly when the feature bound to it is. Whether a feature is static is decided once, when
``features`` interns it, and kept on the feature: its language's expression is static given its inputs (static
atoms, the goal, constants; an input as its bound feature). Indexicals are never static: the scope changes. A language
reads an input's staticness from the feature bound to it, so it never calls back into another language.

The language API
----------------

Every language provides the same API; ``features`` owns the units and runs the loop over it.

.. code-block:: cpp

   class Key;                                                  // what a unit is made for: a DL constructor, a relational
   Key key(ConcreteFeatureView<C> feature);                    // query, a Datalog program, or the feature itself
   class Unit;
   Unit(Key key);
   bool is_static(const Unit& unit);                           // from the task's static predicates and its inputs

   void initialize(Unit& unit, features::Context& context);    // from the context
   bool update(Unit& unit, features::Context& context);        // optional; from the changes since the previous context
   Value<C> value(const Unit& unit, ConcreteFeatureView<C> feature);
   const incremental::Delta<C>& delta(const Unit& unit, ConcreteFeatureView<C> feature);

``features::Units<L>`` maps a language's keys to its units; equal keys share a unit, so a DL subexpression or a Datalog
program with several heads is evaluated once.

The context
-----------

One ``features::Context`` serves every language; a language keeps its scratch in its units, not in a context of its own.

.. code-block:: cpp

   PlanningState context.state();
   Scope context.scope();                                      // the arguments and registers
   Read<C> context.read(Key key);                              // another unit of the language
   Read<C> context.read(InputView<C> input);                   // the feature bound to an input, bound by the hub
   const tyr::planning::AtomDelta& context.changes();          // the atoms added and removed since the previous context
   bool context.delta();                                       // Delta mode

   struct Read<C> { Value<C> value; const incremental::Delta<C>* change; };

A read is the loop below, one level down. Its ``change`` is null unless it starts at the reader's last context: the hub
compares contexts, a unit never does. Changes are not composed: where an input's change starts elsewhere (another
reader read it in between), ``change`` is null. ``update`` returns false where a change it needs is null; the unit is
then initialized.

Before reading a feature's unit, the hub binds the inputs of its concrete feature (``for_each_input``): it reads each
bound feature and keeps its value and change for the context, where ``context.read(input)`` finds them. A language
thus never calls back into the hub or another language, and is compiled on its own; an input a unit does not use is
still evaluated.

``initialize`` keeps what a later ``update`` needs (indexes, previous rows) only where ``context.delta()``.

``update`` is optional. A language without an incremental algorithm (measures, arithmetic, propositional, indexicals)
leaves it out, and ``features`` updates by initializing again and comparing with the previous value: a Boolean or a
number by equality, a relation by its rows added and removed. For this the unit keeps its previous value next to the
current one: two ``ygg`` scratch relations, swapped on each initialization. DL, relational and Datalog provide their
own.

The loop
--------

.. code-block:: text

   read(unit, c):
       if last(unit) == c:                          return
       if static(unit) and last(unit) is set:       return; its change is empty
       if delta mode and last(unit) == previous
          and update(unit, c):                      change from previous
       else:                                        initialize(unit, c); no change
       last(unit) = c

The feature's value and change are then read from its unit (``value``, ``delta``).

State changes
-------------

An evaluator keeps the states of two contexts only: the context it reads in now and the one it read in before
(``previous``). It cannot keep every context a unit was last evaluated in: that is unbounded, and a state being built
is overwritten by the next candidate, so the evaluator copies each of the two. The atoms added and removed between
them are computed by tyr (``tyr::planning::compute_atom_delta``) when a unit first asks for them and kept until the
evaluator moves to another context. No language diffs states itself.

Arguments and registers are indexical features: when the scope changes, their units change like any other, and the
units reading them update from those changes. Nothing is invalidated.

Modes
-----

Full and Delta run the same loop. In Full mode (``FullEvaluationTag``) no unit is updated: every unit is initialized
once per context, without keeping what an update needs. In Delta mode (``DeltaEvaluationTag``) a unit is updated where
it was last evaluated in the evaluator's previous context, a backward move in search included; a unit last evaluated
further back is initialized, since its context's state is no longer kept.

Evaluation is lazy in both modes: a unit is evaluated only when read. Delta mode counts the initializations caused by an
input's change starting elsewhere than the reader's last context; a high count is the signal to refresh a module's
units when a context is entered.

Failure
-------

A unit whose evaluation throws forgets its last context: it is initialized on its next read, and the exception reaches
the reader.

Lifetimes
---------

- A value is valid until its unit is read in another context: a relation is a view of scratch storage its unit owns.
- Storage is ygg and urd only: a unit's relations are ``ygg`` scratch relations, its other data ``urd::Store``
  lists, and ``features::Units<L>`` an ``urd`` map; there are no custom pools.
- Evaluation does not intern, and neither must its caller: a call's arguments and the registers are copied into the
  scope's scratch. A caller interns only what it chooses to keep beyond its own scope (a history in a search node).
