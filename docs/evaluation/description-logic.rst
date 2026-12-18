Description logic
=================

Description logic evaluates its features as described in :doc:`full-and-delta`.

Unit
----

Key: a constructor; equal subexpressions share a unit. Its operands are other keys, read through
``context.read(key)``.

Initialize
----------

Computes the denotation from its operands' denotations (and the objects, for ⊤, ¬ and the like).

Update
------

Applies its operands' changes (an input's: its bound feature's) by the constructor's update rule.
