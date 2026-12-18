Atoms
=====

Atoms evaluates its features as described in :doc:`full-and-delta`.

Unit
----

Key: the concrete feature; each feature is its own unit. A static predicate's atoms and a goal's are static.

Initialize
----------

Inserts the predicate's atoms in the state, or in the goal of the polarity.

Update
------

Applies the state's atom changes of the predicate (``context.changes()``).
