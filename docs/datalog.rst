Datalog programs in policies
============================

A module (``policy``) may define relations by stratified Datalog rules in a ``:datalog`` section, placed after
``:memory`` and before ``:features``. A feature reads a rule head, ``(:head r)``: Datalog is a feature language of its
own, next to description logics and the indexicals. Rules are evaluated by ``runir::kr::datalog::Evaluator``
(:doc:`relational-algebra`, section *Datalog*).

.. code:: text

   (:module (:symbol entry) (:arguments) (:registers) (:entry m0) (:memory m0)
     (:datalog
       (:rule (reach ?x) (marker ?x))
       (:rule (reach ?y) (reach ?x) (edge ?x ?y))
       (:rule (degree ?x ?n) (reach ?x) (count ?n ((edge ?x ?y))))
       (:rule (unmarked ?x) (reach ?x) (not (marker ?x)))
       (:rule (achieved ?x) (triple ?x ?y ?z) (goal triple ?x ?y ?z)))
     (:features
       (:relation (:symbol reach-set) (:head reach))
       (:relation (:symbol unmarked-set) (:head unmarked))
       (:numerical (:symbol reached) (:expression (n_count reach-set)))
       (:numerical (:symbol plain) (:expression (n_count unmarked-set)))
       (:numerical (:symbol total) (:expression (n_add reached plain))))
     (:rules))

Rules
-----

A head whose last term is ``(min t)`` keeps, per row of its other terms, the least value of ``t`` its rules derive
(aggregates in recursion, Zaniolo et al., TPLP 2017; evaluated in order of value, Knuth's generalization of
Dijkstra's algorithm). Every rule of such a head has the ``(min ...)``; it computes the value from its body's minimized
atoms' values only with ``+`` and ``max`` and uses those values nowhere else; a base rule may give a number:

.. code:: text

   (:rule (dist ?x (min 0)) (marker ?x))
   (:rule (dist ?y (min ?v)) (dist ?x ?w) (edge ?x ?y) (= ?v (+ ?w 1)))
   (:rule (to-target (min ?w)) (dist ?x ?w) (target ?x))

Other rules read such a head like any relation, its least value as its last column. Which of these programs runir
searches goal-directed instead of evaluating completely, and how distances and must-pass objects are written as rules,
:doc:`relational-algebra` states (*Weighted strata and goal searches*).

``(:rule HEAD LITERAL...)``, the head an atom over distinct variables. Literals:

- ``(r t...)``: ``r`` is a head of the section, a feature (below), a register or argument of the module (a concept one
  has one column, a role one two; a concept register holds one object, a role register one pair; a Boolean argument
  is nullary, with its row iff true; a numerical argument has one row, holding its value), or a domain predicate
  (static, fluent or derived; names as the PDDL parser stores them, lower case; ``object`` holds every object);
- ``(goal p t...)``: the goal's positive literals of predicate ``p``; ``(goal (not (p t...)))`` its negative literals;
- ``(not (r t...))``, and ``(not (goal ...))`` for a goal atom the goal does not contain; ``(= a b)``, ``(!= a b)``,
  ``(< a b)``, ``(<= a b)``, ``(> a b)``, ``(>= a b)``;
- ``(= ?z (op a b))`` with ``op`` one of ``+ - * / min max``, binding ``?z`` from bound terms (in order, so later
  literals may read it). Numbers are runir's: the largest value is infinity, ``+`` and ``*`` saturate to infinity,
  ``-`` at 0, division by 0 is infinity;
- aggregates ``(count ?n (LITERAL...))``, ``(sum ?n ?v (LITERAL...))``, ``(min ?n ?v (...))``, ``(max ?n ?v (...))``,
  grouped by the variables that the rule's other atoms bind; COUNT and SUM are 0 for an empty group.

Terms are ``?variables``, domain constants, or numbers (digits). Every variable of the head, a negated atom or a
comparison must occur in a positive atom; negation and aggregation must be stratified. Violations are reported at the
offending rule.

Names
-----

- ``(:relation (:symbol s) (:head r))`` is the rows of the head ``r``, of any arity; one of arity 1 or 2 can be loaded
  into registers like any relation feature of that arity. A module prints such features back as ``(:head r)`` and its
  ``:datalog`` rules as written, so that a printed module parses again.
- ``(:boolean (:symbol s) (:head r))`` is true iff the nullary head ``r`` has its row;
  ``(:numerical (:symbol s) (:head r))`` is the least value of the unary head ``r``, infinity if it has no row. The
  column should hold numbers, as a ``(min ...)`` head, an aggregate or arithmetic gives them:

  .. code:: text

     (:rule (to-target (min ?w)) (dist ?x ?w) (target ?x))
     (:rule (reachable) (to-target ?w))
     ...
     (:numerical (:symbol distance) (:head to-target))
     (:boolean (:symbol can-reach) (:head reachable))

- A rule body may read a feature by name: a relation feature (its arity's columns: one for a concept, two for a role,
  a query's columns), a Boolean feature (nullary, its row iff true) or a numerical feature (one row holding the
  value).
- A DL expression may name another feature: ``(n_add reached plain)``, ``(c_or start reachable)``,
  ``(n_count pairs)``. The name of a DL feature stands for that feature's expression, so evaluation is shared. The name
  of a head's feature is read through an input of the expression: a head of arity 1 as a concept, of arity 2 as a
  role, a nullary or unary one as a Boolean or numerical feature (heads of other arities are not read in DL
  expressions). Bare feature names must not start with the reserved prefixes ``c_``, ``r_``, ``b_``, ``n_`` or ``q_``.
- Features are resolved at their first reference, in any order; a feature that reaches itself is an error. Head names
  must differ from predicates and features.
- A section is one program: a rule may not read a feature that reads the program's heads (that would need a second
  program evaluated after the first). Define such a feature as a rule instead.

Evaluation
----------

Each head that a feature reads has its own program (``datalog::adaptors::Program``, a record of the policy
repository), with that head as its one output, so that reading a head evaluates only the strata it depends on: the
section's rules in the repository's ``Repository``, and per input slot the relation feature it reads (a DL
feature over an atomic state or goal query for a predicate, ``q_concept`` / ``q_role`` for a feature's concept or role,
``q_boolean`` / ``q_numerical`` for a Boolean or numerical one, its query otherwise; ``q_empty`` for the slots the head
does not depend on). Each relation carries its name (a head's name, or a description of an input), which is part of
the relation's identity. A head's feature (``datalog::adaptors::ConcreteFeature``) names its program and head.

Datalog features are evaluated after the DL features they read (the features' strata, ``features::ModuleEvaluation``),
one evaluator per program and kind of context (source, target, call). A program is evaluated in a state only when a
feature first reads one of its heads there, once per state:

- Full evaluation: a program is evaluated from its inputs' rows.
- Delta evaluation: a program is initialized from its inputs once, then updated from the exact changes its inputs'
  languages report (counting, Delete and Rederive, and goal searches kept across states); where it skipped a state or an
  input knows no exact change, it is initialized again, comparing the rows with those read before. Its heads' changes are exact in turn, so
  that DL expressions reading them are updated as well. Static input slots are read once.

DL constructors as rules
------------------------

Every DL constructor, and each measure (``b_nonempty``, ``n_count``), has a formulation as rules; the test ``DatalogExpressesTheDlConstructors`` checks each one
(``tests/fixtures/kr/description_logic/expressivity/cases.json``) against the constructor along a random walk, in full and
incremental evaluation. The patterns, for the head ``r``:

.. list-table::
   :header-rows: 1

   * - Constructor
     - Rules
   * - ``c_not C``
     - ``(r ?x) (object ?x) (not (c ?x))``
   * - ``c_all R C``
     - ``(viol ?x) (r ?x ?y) (not (c ?y))``; ``(r ?x) (object ?x) (not (viol ?x))``
   * - ``c_some R C``
     - ``(r ?x) (r ?x ?y) (c ?y)``
   * - ``c_at_least n R C``
     - ``(r ?x) (object ?x) (count ?k ((r ?x ?y) (c ?y))) (>= ?k n)`` (``<=``, ``=`` for ``c_at_most``, ``c_exactly``)
   * - ``c_subset R S``
     - ``(viol ?x) (r ?x ?y) (not (s ?x ?y))``; ``(r ?x) (object ?x) (not (viol ?x))``
   * - ``c_fillers R a b``
     - ``(r ?x) (r ?x a) (r ?x b)``
   * - ``r_complement R``
     - ``(r ?x ?y) (object ?x) (object ?y) (not (r ?x ?y))``
   * - ``r_transitive_closure R``
     - ``(t ?x ?y) (r ?x ?y)``; ``(t ?x ?z) (t ?x ?y) (r ?y ?z)`` (reflexive: base ``(object ?x) (object ?y) (= ?x ?y)``)
   * - ``b_lt A B``
     - ``(r) (not (a)) (b)`` (Booleans compare as numbers, false < true)
   * - ``n_count C``, ``n_add A B``
     - ``(r ?n) (count ?n ((c ?x)))``; ``(r ?z) (a ?x) (b ?y) (= ?z (+ ?x ?y))``

Constants (``c_bot``, ``b_const``, ``n_const``) need a body: ``(object ?x)``, with ``(!= ?x ?x)`` for false.
