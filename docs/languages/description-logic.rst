Description logic
=================

Concepts and roles: textbook description logic constructors. Concept and role names are inputs: any relation
feature of arity 1 or 2, such as the state's atoms of a predicate, ``(c_and (q_atomic_state "ball") (c_not
(q_atomic_state "free")))`` (:doc:`atoms`).

Syntax
------

- Records: One record per constructor, of category ``ConceptTag`` (arity 1) or ``RoleTag`` (arity 2).
- Repository: ``runir::kr::description_logic::Repository``.

Parsed by ``runir::kr::description_logic::parser``. ``C``, ``D`` are concepts, ``R``, ``S`` roles, ``Δ`` the objects; ``R(a)`` is ``{b | (a, b) ∈ R}``.

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(c_bot)``
     - ∅
   * - ``(c_top)``
     - Δ
   * - ``(c_and C D)``
     - ``C ∩ D``
   * - ``(c_or C D)``
     - ``C ∪ D``
   * - ``(c_not C)``
     - ``Δ \ C``
   * - ``(c_all R C)``
     - ``{a | R(a) ⊆ C}``
   * - ``(c_some R C)``
     - ``{a | R(a) ∩ C ≠ ∅}``
   * - ``(c_at_least n R)``
     - ``{a | |R(a)| ≥ n}``
   * - ``(c_at_most n R)``
     - ``{a | |R(a)| ≤ n}``
   * - ``(c_exactly n R)``
     - ``{a | |R(a)| = n}``
   * - ``(c_at_least n R C)``
     - ``{a | |R(a) ∩ C| ≥ n}``
   * - ``(c_at_most n R C)``
     - ``{a | |R(a) ∩ C| ≤ n}``
   * - ``(c_exactly n R C)``
     - ``{a | |R(a) ∩ C| = n}``
   * - ``(c_subset R S)``
     - ``{a | R(a) ⊆ S(a)}``
   * - ``(c_same_as R S)``
     - ``{a | R(a) = S(a)}``
   * - ``(c_fillers R "o1" … "ok")``
     - ``{a | {o1, …, ok} ⊆ R(a)}``
   * - ``(c_one_of "o1" … "ok")``
     - ``{o1, …, ok}``
   * - ``(c_nominal "o")``
     - ``{o}``
   * - ``(r_universal)``
     - ``Δ × Δ``
   * - ``(r_and R S)``
     - ``R ∩ S``
   * - ``(r_or R S)``
     - ``R ∪ S``
   * - ``(r_complement R)``
     - ``(Δ × Δ) \ R``
   * - ``(r_inverse R)``
     - ``{(b, a) | (a, b) ∈ R}``
   * - ``(r_composition R S)``
     - ``{(a, c) | ∃b: (a, b) ∈ R, (b, c) ∈ S}``
   * - ``(r_transitive_closure R)``
     - ``R⁺``
   * - ``(r_reflexive_transitive_closure R)``
     - ``R*``
   * - ``(r_restriction R C)``
     - ``{(a, b) ∈ R | b ∈ C}``
   * - ``(r_identity C)``
     - ``{(a, a) | a ∈ C}``

Inputs
------

``Input<C>`` for ``C`` in ``ConceptTag``, ``RoleTag``: a relation feature of arity 1 or 2.

Outputs
-------

``runir::kr::description_logic::outputs::ConcreteFeature<C>`` for ``C`` in ``Categories``: ``RelationTag``: a concept (arity 1) or a role (arity 2).
