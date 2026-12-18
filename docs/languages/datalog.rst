Datalog
=======

Datalog with stratified negation and its rule extensions; a program's heads are features.

Syntax
------

- Records: ``Program``; relation symbols, rules, literals and terms.
- Repository: ``runir::kr::datalog::Repository``.

Parsed by ``runir::kr::datalog::parser``. ``t`` are terms (``?variables``, constants, numbers); a program's relations are its inputs or derived. A
predicate in a rule body is an input bound to an atoms feature (:doc:`atoms`), a named feature an input bound to it.
Comparisons and arithmetic act on terms inside a rule, not on features, so they keep Datalog's own operators (``<``,
``+``, …) rather than the ``b_``/``n_`` constructors. A head's columns are named positionally by
``features::relation_columns(arity)``, so a measure names them, as in ``(n_min x1 (:relation h))``.

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(:datalog rule …)``
     - a program
   * - ``(:rule (h t …) literal …)``
     - ``h(t …) ← literal ∧ …``
   * - ``(:rule (h t … (min t)) literal …)``
     - as above, keeping the least last term per tuple
   * - ``(p t …)``
     - the atom ``p(t …)``
   * - ``(not (p t …))``
     - ``¬p(t …)``
   * - ``(goal p t …)``
     - the goal atom ``p(t …)``
   * - ``(goal (not (p t …)))``
     - the negative goal atom ``p(t …)``
   * - ``(op t1 t2), op ∈ = != < <= > >=``
     - the comparison ``t1 op t2``
   * - ``(= ?v (op t1 t2)), op ∈ + - * / min max``
     - ``?v = t1 op t2``
   * - ``(f ?v [?w] (literal …)), f ∈ count sum min max``
     - ``?v = f`` over the solutions of the literals (of ``?w``)
   * - ``(:relation (:symbol s) (:head h))``
     - feature ``s``: the rows of ``h``

Inputs
------

``Input<C>`` for ``C`` in ``RelationTag``: a relation read by the program's rules.

Outputs
-------

``runir::kr::datalog::outputs::ConcreteFeature<C>`` for ``C`` in ``Categories``: ``RelationTag`` (a head).
