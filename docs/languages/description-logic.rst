Description logic
=================

Concepts and roles: textbook description logic constructors over the state and goal interpretation.

Syntax
------

- Records: One record per constructor, of category ``ConceptTag`` (arity 1) or ``RoleTag`` (arity 2).
- Repository: ``runir::kr::description_logic::Repository``.

Parsed by ``runir::kr::description_logic::parser``. ``C``, ``D`` are concepts, ``R``, ``S`` roles, ``Δ`` the objects, ``s`` the state, ``g`` the goal; ``R(a)`` is ``{b | (a, b) ∈ R}``.

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(c_bot)``
     - ∅
   * - ``(c_top)``
     - Δ
   * - ``(c_atomic_state "p")``
     - ``{a | p(a) ∈ s}``
   * - ``(c_atomic_goal "p" true|false)``
     - ``{a | p(a)}`` in ``g``, positive (true) or negative (false)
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
   * - ``(r_atomic_state "p")``
     - ``{(a, b) | p(a, b) ∈ s}``
   * - ``(r_atomic_goal "p" true|false)``
     - ``{(a, b) | p(a, b)}`` in ``g``, positive or negative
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
