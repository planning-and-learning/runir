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

Python
------

Checks
------
