runir
=====

runir implements knowledge representations for planning (description logics, policy sketches and module programs) on
top of tyr, in C++ with Python bindings (``pyrunir``). The
`README <https://github.com/planning-and-learning/runir#readme>`__ introduces it; these pages document parts of it
in detail.

The rules the planning-and-learning libraries share are documented in
`brokkr <https://planning-and-learning.github.io/brokkr/>`__.

.. toctree::
   :maxdepth: 2
   :caption: Overview

   overview/layout

.. toctree::
   :maxdepth: 2
   :caption: Features

   features/categories-and-values
   features/features-inputs-outputs

.. toctree::
   :maxdepth: 2
   :caption: Languages

   languages/atoms
   languages/indexicals
   languages/description-logic
   languages/relational-expressions
   languages/datalog
   languages/measures
   languages/arithmetic
   languages/propositional

.. toctree::
   :maxdepth: 2
   :caption: Evaluation

   evaluation/full-and-delta
   evaluation/joint-evaluation
   evaluation/atoms
   evaluation/indexicals
   evaluation/description-logic
   evaluation/relational-expressions
   evaluation/datalog
   evaluation/measures
   evaluation/arithmetic
   evaluation/propositional

.. toctree::
   :maxdepth: 2
   :caption: Policies

   policies/policies

.. toctree::
   :maxdepth: 2
   :caption: Modules

   modules/modules

.. toctree::
   :maxdepth: 2
   :caption: Programs

   programs/programs
   programs/proof-search

.. toctree::
   :maxdepth: 2
   :caption: Classifiers

   classifiers/classifiers

.. toctree::
   :maxdepth: 2
   :caption: Relational engine

   relational/algebra
   relational/incremental-relations
   relational/distances
   relational/query-optimization

.. toctree::
   :maxdepth: 2
   :caption: Python

   python/serialization
   python/explore
