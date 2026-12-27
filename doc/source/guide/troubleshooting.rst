Troubleshooting
===============

.. contents::
   :local:
   :depth: 1

How to find the problem
-----------------------

- Read the first error on the terminal. The ones after it are often caused by the first one.
- Start with a small number of streamlines, e.g., ``--seed_count 100``, and without any pathway rules. Then add the rules one by one.
- Check the inputs with the :doc:`info <../commands/info>` command, which displays the dimensions and orientation of images, and the bounding box of surfaces.
- `track` writes a .json file next to the output, which has the options that were used and the number of streamlines that were discarded for each reason.


Trekker does not start
----------------------

**Permission denied (Linux and macOS):** Make the file executable with ``chmod +x trekker``.

**Missing OpenMP or libomp (macOS):** See the `installation section <../index.html#installation>`__.

**"Output file already exists":** Trekker does not overwrite files unless ``--force`` or ``-f`` is used.

**\-\-useCuda gives an error:** The executable must be built with CUDA support, and there must be an NVIDIA GPU. The executables that can be downloaded do not have GPU support. See the `Readme <https://github.com/dmritrekker/trekker/tree/main>`__ file.


There are no streamlines, or tracking takes too long
----------------------------------------------------

``--seed_count`` is the number of streamlines to *keep*. Discarded ones are not counted, so tracking continues until there are enough streamlines. If no streamline is kept for 2 minutes, Trekker stops with the message *Reached idle time limit*, and writes the streamlines that were computed until then. This limit can be changed with ``--idleTimeLimit``. To limit the total time, use ``--runTimeLimit``. Both are in minutes.

The report at the end shows the reason. Look for the largest number. If all the numbers are small although tracking takes long, then there is a problem with the seeds, which are not counted in the report:

- The seeds can be inside the region of a stop rule. These are not used. For example, seeds can't be in the region of a ``stop_before_entry`` rule.
- If the seed is a closed surface, its normals can be pointing inwards. Then no point is inside the surface, and Trekker can continue without stopping at the time limits. Fix the surface with the ``flipNorm`` command, see :doc:`surface <../commands/surface>`.

Otherwise:

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Report
     - What to check
   * - Initialization at the seed failed
     - There is not enough FOD at the seeds.

       - The seed can be at a wrong place. Compare it with the FOD image using `info`, or open both in an image viewer. They must be in the same physical space.
       - ``--minDataSupport`` can be too high. The default, 0.05, may not suit your FOD, because the scale of the values depends on the software that computed it.
   * - Required region not found
     - The streamlines do not follow a require rule, e.g., they do not reach the region.

       - Track without the rule, and view the result together with the region.
       - Without ``_A`` or ``_B``, ``require_end_inside`` needs *both* ends in the region. Use ``require_end_inside_A`` if one end is enough.
       - Many discarded streamlines are normal when only a few fibers from the seed go to the region.
   * - Reached discard region
     - The streamlines enter or exit a region that they should not. Check the regions of the ``discard_if_enters`` and ``discard_if_exits`` rules, which can be larger than intended.
   * - Ended inside discard region
     - The streamlines end in the region of a ``discard_if_ends_inside`` rule.
   * - Required order not satisfied
     - The streamlines reach the regions, but not in the given order. Check the order of the rules, or remove ``--inOrder``.
   * - Can't meet stop condition
     - There was no suitable point to stop the streamline as the rule says. A few of these are normal.
   * - Too short, too long
     - Check ``--minlength`` and ``--maxlength``, which are in mm. To keep the streamlines that reach the maximum length, use ``--stopAtMax``.
   * - Discarded by HARP
     - The streamlines are implausible. Some are expected. If there are too many, check that the segmentation is aligned with the FOD image. See :doc:`harp <../commands/harp>` for the rules, and use ``--harp_keep all`` to see the discarded ones.


Streamlines go in the wrong directions
--------------------------------------

If streamlines are very short, or do not follow known bundles such as the corpus callosum, then the directions of the FOD may not match the image. There are different conventions for these. Use ``--orderOfDirections`` to flip or reorder them, as explained in :doc:`FOD`. For example, ``--orderOfDirections xYZ`` flips the first direction.

To find the correct one, track a well known bundle with a few hundred streamlines, and compare the results. The wrong order still gives streamlines, but these are usually shorter. For example, when the order is changed to ``yXZ`` in step 3 of the :doc:`quickstart`, the median length decreases from about 100 mm to 20 mm.


Errors about pathway rules
--------------------------

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Error
     - Solution
   * - Stop rules can only be used with a seed.
     - Add a ``--seed``.
   * - stop options can be used with seeded "two_sided" tracking only when rules are defined for each side.
     - Add ``_A`` or ``_B`` to the rules, e.g., ``stop_after_entry_A``, or use ``--oneSided``.
   * - Pathway rule side defined wrongly. All rules must have a side, or non of them can have a side.
     - Add ``_A`` or ``_B`` to all the rules, or to none of them.
   * - "require_entry" can't have a side definition without a seed
     - Remove ``_A`` or ``_B``, or add a ``--seed``. This is the same for the other rules, except ``require_end_inside``.
   * - "req_end_inside" must have a side definition when used without a seed
     - Use ``require_end_inside_A``. To require both ends to be in regions, add another rule with ``require_end_inside_B``.
   * - Rules can't have sides when "one_sided" option is used.
     - Remove ``_A`` and ``_B``, or ``--oneSided``.

See :doc:`pathways` for the details of the rules.


Filtering gives unexpected results
----------------------------------

**Streamlines that were computed with a rule do not follow the same rule in filter.** This can happen when the ends are exactly on the border of a region. If streamlines need to end inside, use ``stop_after_entry`` or ``stop_before_exit`` instead of ``stop_at_entry`` or ``stop_at_exit``. Files with float16 numbers, e.g., .trx files written with ``--dtype float16``, are also not precise enough. See :doc:`pathways` for details.

**A few streamlines change each time that filter is run with a seed.** The seed is a random point of the streamline in the seed region. Use ``--seed_trials 100`` to try other points when one does not work.

**Fields of the tractogram are lost.** The output of `filter` does not have them. The :doc:`select <../commands/select>` command keeps the fields.

**Inside and outside of a surface are swapped.** Normals of closed surfaces must point outwards. Fix the surface with the ``flipNorm`` command, see :doc:`surface <../commands/surface>`.


Getting help
------------

If the problem continues, please open an issue in our `GitHub repository <https://github.com/dmritrekker/trekker/issues>`__. Please include the command, the messages on the terminal, and the version, which is shown when ``trekker`` is run without any options. The .json file of `track` has all of these except the messages. Please check first that file names in it do not have any personal information.
