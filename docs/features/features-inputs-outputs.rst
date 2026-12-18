Features, inputs and outputs
============================

A feature is a named or anonymous value a policy or a classifier reads. Every feature language provides the same API,
under the same names; languages differ only in their records and in how they initialize and update a unit.

Features
--------

``features::Feature<C>`` is a record of ``features::Repository``: a variant over the concrete features of every
language whose ``Categories`` contain ``C``. A concrete feature is a record of its language's repository (nested in
``features::Repository``), viewed as ``L::outputs::ConcreteFeatureView<C>``; every record of a language has such a
``<Record>View`` alias over its language's repository. ``features::evaluate(feature, context)`` and
``features::change(feature, context)`` read its value and its change; they are the only entry points.

The language API
----------------

Every language ``L`` (namespace ``runir::kr::L``) has these parts. :doc:`/languages/indexicals` and the other language
pages fill them in.

.. list-table::
   :header-rows: 1

   * - Part
     - Headers
     - API
   * - Syntax
     - ``L/syntax/``
     - ``Repository``, records, ``ast``, ``parser``
   * - Inputs
     - ``L/inputs/syntax/``, ``L/inputs/semantics/``
     - ``inputs::Categories``, ``inputs::Input<C>``
   * - Outputs
     - ``L/outputs/syntax/``
     - ``outputs::Categories``, ``outputs::ConcreteFeature<C>``
   * - Evaluation
     - ``L/outputs/semantics/``
     - ``Key``, ``key``, ``Unit``, ``is_static``, ``initialize``, ``update`` (optional), ``value``, ``delta``, over
       one ``features::Context`` (:doc:`/evaluation/full-and-delta`)

.. _surface-syntax:

Surface syntax
--------------

Every language writes its forms by one rule:

- ``(:keyword name)`` **refers** to something declared by name: a named feature ``(:relation X)``, a register
  ``(:register r)``, an argument ``(:argument x)``, a Datalog head ``(:head h)``; file sections (``(:entry m)``,
  ``(:datalog …)``, ``(:rule …)``) take the same form;
- ``(prefix_op operand …)`` **constructs** a value from operands, the prefix naming the category it yields: ``c_``
  concept, ``r_`` role, ``q_`` query, ``b_`` Boolean, ``n_`` number.

Inputs
------

An input is where a language reads another feature: ``L::inputs::Input<C>``, a record holding the index of the
``features::Feature<C>`` bound to it (``input.feature()``). A unit reads it through ``context.read(input)``, which
returns the bound feature's value and change. A language without inputs has an empty
``inputs::Categories``.

Outputs
-------

A concrete feature is what a language contributes to ``features::Feature<C>``: ``L::outputs::ConcreteFeature<C>``
for every ``C`` in ``L::outputs::Categories``. Its view provides:

- ``for_each_input(visit)``: the inputs it reads, each once;
- ``syntactic_complexity()``: its size, for feature selection;
- formatting through ``fmt``.
