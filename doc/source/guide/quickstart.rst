Quick start
===========

This page shows how to track and view the left optic radiation, which connects the lateral geniculate nucleus (LGN) to the primary visual cortex (V1). It takes a few minutes, and all the files are provided.

|

**1. Get Trekker and the data**

- Download the executable for your operating system, as explained in the `installation section <../index.html#installation>`__.
- Download and extract `tests.zip <https://github.com/dmritrekker/trekker/releases/download/v1.0.0/tests.zip>`__. If you have the source code, then you already have these files under the ``tests`` folder.
- Copy the executable into the ``testData`` folder and rename it to ``trekker`` (``trekker.exe`` on Windows). Then open a terminal in this folder.

We will use three files:

- ``FOD.nii.gz``: fiber orientation distribution (FOD) image of a whole brain, with 1.25 mm voxels
- ``L_LGN.vtk``: surface of the left LGN
- ``L_V1.vtk``: surface of the left V1

On Linux and macOS, use the commands below as they are. On Windows, use ``trekker`` instead of ``./trekker``, and write each command on a single line without the ``\``.

|

**2. Check that Trekker works**

.. code-block:: bash

    ./trekker info FOD.nii.gz

This displays the dimensions of the image, 145 x 174 x 145 x 15, and its orientation. If there is a *permission denied* error, see :doc:`troubleshooting`.

|

**3. Track from the LGN**

.. code-block:: bash

    ./trekker track FOD.nii.gz \
              --seed L_LGN.vtk \
              --seed_count 1000 \
              --output LGN.vtk

Streamlines start from random points in the LGN and go in both directions, until the FOD gives no more support. This takes a few seconds. At the end, the report shows 1000 streamlines:

.. code-block:: text

    Success: 1000      Discard: 0      Fail: 0      Total: 1000

There are two outputs: the tractogram, ``LGN.vtk``, and ``LGN.json``, which has the options and the report.

|

**4. Keep only the ones that reach V1**

.. code-block:: bash

    ./trekker filter LGN.vtk \
              --pathway require_entry L_V1.vtk \
              --output LGN_to_V1.vtk

About 200 of the 1000 streamlines enter V1. Your number will be a little different, because the seeds are random.

|

**5. Track the optic radiation**

It is better to use the rules during tracking. Trekker then continues until there are enough streamlines that follow them:

.. code-block:: bash

    ./trekker track FOD.nii.gz \
              --seed L_LGN.vtk \
              --seed_count 500 \
              --pathway stop_after_entry_A L_V1.vtk \
              --pathway require_end_inside_A L_V1.vtk \
              --maxlength 150 \
              --output OR.vtk \
              --report

- ``stop_after_entry_A`` stops the streamlines just after they enter V1.
- ``require_end_inside_A`` keeps only the streamlines with an end in V1.
- ``_A`` means that the rule is for one side of the seed. The other side, B, has no rules here. See :doc:`pathways` for all the rules.
- ``--maxlength`` discards the streamlines that are longer than 150 mm.

The output has 500 streamlines. About 10 times more streamlines were computed, and the report shows why the others were discarded. Most of them did not reach V1, i.e., *Required region not found*.

|

.. figure:: ../figures/quickstart.svg
    :width: 100%
    :alt: Results of the quick start

    Results of steps 3, 4 and 5, with the LGN in orange and V1 in blue.

|

**6. View the result**

- Open ``OR.html`` in a web browser. This is the report that is written with the ``--report`` option. It has the lengths of the streamlines, density images and a 3D view. See :doc:`report <../commands/report>` for details.
- To make figures, open ``OR.vtk``, ``L_LGN.vtk`` and ``L_V1.vtk`` in `Paraview <https://www.paraview.org/>`__. See the :doc:`tutorial` for some tips.

|

**Next steps**

- To use your own data, you need an FOD image, see :doc:`FOD`.
- To adjust the tracking parameters, see the tips in the :doc:`tutorial`.
- To track the whole brain with anatomical constraints, see :doc:`anatomicalConstraints`.
- If the result is not what you expect, see :doc:`troubleshooting`.
