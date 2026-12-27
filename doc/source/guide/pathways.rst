Pathways
========

Definitions
-----------

Trekker allows for a variety of pathway rules to apply anatomical constraints for fiber tracking and filtering. Before reading the rules in detail, please check the illustration below for definitions:

.. figure:: pathways.svg
	:scale: 30 %
	:alt: Trekker's pathways

	When a seed is provided, Trekker regards each streamline to be composed of two sides, which are called **A** and **B**.

.. tip::

   - Trekker automatically determines the sides as **A** or **B** based on how they meet the user defined pathway rules, i.e., if the first side meets the criteria for **B** then Trekker assigns it as side **B**.
   - When a **seed** is not provided, rules with **_A** or **_B** options can not be used. The only exception is **require_end_inside**, which *must* have **_A** or **_B** when there is no seed.
   - You can disable the default \"two-sided\" *tracking* or *filtering* by using the ``--oneSided`` option.




Rules
-----

Trekker offers powerful options for specifying pathway definitions. Rules can be defined using the ``--pathway`` option followed by one of the below rules:


- Require rules
   - **require_entry**: Pathway has to enter the region
   - **require_exit**: Pathway has to enter and then exit the region
   - **require_end_inside**: Pathway has to end inside the region. Use **require_end_inside_A** if one end is enough. Without **_A** or **_B**, *both* ends have to be inside.

- Discard rules
   - **discard_if_enters**: Pathway can't enter the region
   - **discard_if_exits**:  Pathway can enter but can't exit the region
   - **discard_if_ends_inside**: Pathway can enter but can't end inside the region

.. figure:: ../figures/pathway_rules.svg
    :width: 100%
    :alt: Require and discard rules

    Streamlines that are kept (green) and discarded (red, dashed) by each rule. There is no seed here, and the streamlines go from left to right.

**require_exit** and **discard_if_exits** follow the streamline from its seed. When there is no seed, they follow the order of the points instead. A streamline that starts inside the region and leaves it has also exited, but one that starts outside and ends inside has not. The result therefore depends on the direction in which such streamlines are saved.

- Stop rules (requires a *seed* to be defined first, and either **_A** or **_B**, or the ``--oneSided`` option)
   - **stop_at_entry**: If a pathway enters the region, it will be truncated at the point of entry. The end point will be *precisely* the region border.
   - **stop_before_entry**: If a pathway is about to enter the region, it will be truncated just before it enters there. The end point will be outside the region.
   - **stop_after_entry**: If a pathway enters the region, it will be truncated just after it enters there. The end point will be inside the region.
   - **stop_at_exit**:  If a pathway exits the region, it will be truncated at the point of exit. The end point will be *precisely* the region border.
   - **stop_before_exit**: If a pathway is about to exit the region, it will be truncated just before it exit. The end point will still be inside the region.
   - **stop_after_exit**: If a pathway exits the region, it will be truncated just after it exits. The end point will be outside the region.

.. figure:: ../figures/stop_rules.svg
    :width: 100%
    :alt: Stop rules

    Where streamlines end with each stop rule. Before and after are 1 micrometer away from the border, which is exaggerated here.

.. 
   **Why stop before / at / after?**

   - Trekker supports surface meshes for tracking and filtering.
   - A surface has a 2D boundary, which requires further considerations for tractography.

   **Example:**

   - Using the **stop_at_entry** rule, a whole-brain tractogram is obtained so that streamlines are truncated *exactly* at the white-matter gray-matter interface, defined with a surface mesh.

   **Question:** What happens when the user later wants to extract a specific fiber bundle using a portion of the same surface?

   **Answer:** In that case, some streamlines will follow the defined rule, but others will not. This occurs because the initial truncation places the end-point on the border with precision defined by float32 computations. Therefore, during a subsequent check, it is not guaranteed that the point will be recognized as being inside the surface. Ends are checked strictly, without any tolerance: **require_end_inside** keeps, and **discard_if_ends_inside** discards, only the ends that are inside. Providing the *before* and *after* options allows the user more flexibility for setting their rules. For example, if streamlines need to end inside a surface, use **stop_after_entry** or **stop_before_exit** instead of **stop_at_entry** or **stop_at_exit**.

**The rules can be further fine-tuned using the following options:**

- With ``--inOrder`` option is used, `require_entry` and `require_exit` rules are adhered to in the order that they are specified.

- Trekker supports the definition of seed regions for both *tracking* and *filtering*, using the ``--seed`` or ``-s`` options.

- When a seed is defined for *filtering*, all the streamlines are treated as if they were computed using that region as the seed. This means that if only a seed is provided without any other filtering option, the result is almost the same as when only the `require_entry` rule is defined. A few streamlines can be missing, because a random point of the streamline is used as the seed, and this point can be too close to the border of the region. To try other points too, use ``--seed_trials``, e.g., ``--seed_trials 100``.

- The following filtering features can only be used when a seed is defined:

   - **Side-specific filtering:** The above pathway rules can be defined separately for each side of the track, using `_A` and `_B` extensions, e.g., `require_entry_A` or `discard_if_ends_inside_B`. Here, the seed is considered to be somewhere between the end points A and B. If one of the pathway rules is defined using the `_A` or `_B` extensions, then all the other rules must also have an `_A` or `_B` extension.

     How the sides are found:

     - Require and stop rules tell which end is on which side: the side that first reaches the region of an `_A` rule is side A.
     - A discard rule with `_A` only discards the streamline if side A breaks it, and similarly for `_B`. Therefore, a side that breaks a discard rule for B is considered to be side A.
     - The order of the require and discard rules does not matter, unless ``--inOrder`` is used.
     - If there are only discard rules, then nothing tells the sides, and the rules are used for both sides. For example, `discard_if_enters_A` alone gives the same result as `discard_if_enters`.

     For example, ``-p require_entry_A region.vtk -p discard_if_enters_B region.vtk`` keeps the streamlines that enter the region on one side of the seed, but not on the other side.

   - **One-sided filtering:** The ``--oneSided`` option can only be used when pathway rules are not side-specific. When ``--oneSided`` is used, starting from the seed, only one side of the track is taken into account, the other side is ignored, and it will not appear in the output. One end of the streamline is then the seed point, so `require_end_inside` only keeps the streamlines if the seed point is inside the region too. To track from a seed until a region, use `stop_after_entry` together with `require_entry` instead.

   - **Skipping seed:** The ``--skipSeed`` option can only be used together with ``--oneSided``. When ``--skipSeed`` is enabled, the output tracks only have one point that falls within the seed, and that point is one of the endpoints of the tracks.

   - **Using stop rules:** All stop rules need a seed. They also need a side, e.g., `stop_after_entry_A`, unless ``--oneSided`` is used.




.. figure:: ../figures/sides.svg
    :width: 100%
    :alt: Sides of a streamline

    The two sides of a streamline, and how rules with **_A** and **_B** are applied to them.

**Example:** The figure below finds the corticospinal tract in a whole-brain tractogram using two rules. ``harp_L2.vtk`` is made with :doc:`prepHarp <../commands/prepHarp>`, where the brain stem has the label 4:

.. code-block:: bash

    ./trekker filter wholeBrain.vtk \
              --pathway require_entry precentral.vtk \
              --pathway require_end_inside_A harp_L2.vtk harp,4 \
              --output CST.vtk

.. figure:: ../figures/pathway_example.svg
    :width: 100%
    :alt: Finding the corticospinal tract

    Streamlines of HCP subject 100307. The precentral gyrus is orange.


Regions
-------

Trekker supports the following to be used together with the *seed* and *pathway rule* definitions:

.. figure:: ../figures/regions.svg
    :width: 100%
    :alt: Types of regions

    Types of regions. Points in the colored areas are inside.

- **Sphere:**
  e.g. ``-p require_entry 1.2,2.4,33.2,4`` defines a sphere using x,y,z,r notation.

- **Image files (.nii, .nii.gz):** The use of images are interpreted in six different ways:

  1. If only an integer type image is provided, as in ``img.nii``, then it is considered as a mask that is created by thresholding values above zero. During filtering, nearest neighbor interpolation is used.
  2. If only a floating type image is provided, as in ``img.nii``, then it is considered to provide partial volume fraction. A value above zero is considered inside, and during filtering, linear interpolation is used.
  3. If an image is provided followed by ``label``, as in ``img.nii label``, then it is considered as a mask that is created by thresholding values above zero. During filtering, nearest neighbor interpolation is used.
  4. If an image is provided followed by ``pvf``, as in ``img.nii pvf``, then it is considered to provide partial volume fraction. A value above zero is considered inside, and during filtering, linear interpolation is used.
  5. If an image is provided followed by ``label`` and an integer, as in ``img.nii label 1023``, then the provided integer value is considered as a label and a label image is created only using that value. During filtering, nearest neighbor interpolation is used.
  6. If an image is provided followed by ``pvf`` and an integer, as in ``img.nii pvf 0``, then it is considered that the input image is 4-dimensional, where the 4th dimension contains partial volume fractions, and the provided integer indicates the volume to use for filtering. A value above zero is considered inside, and during filtering, linear interpolation is used.

- **Surface files (.vtk, .gii):**

  1. Surfaces can be provided only as they are, as in ``-s surf.vtk``.
  2. If the surface is followed by x,y,z,r notation, as in ``-s surf.vtk 1.2,2.4,33.2,4``, then a disc centered at x,y,z with radius r is extracted and used for the rule.
  3. If the surface is followed by a string and an integer, as in ``-s surf.vtk label,3``, then the surface is considered to contain a field with the provided string. The integer is used as a label, which is used for filtering, e.g., a surface containing labels for different parts of the brain can be used for filtering.
  4. If the surface is defined as in ``-s surf.vtk fileName,VERT,int,3``, then the fileName is considered to contain labels for each VERTices, the file contains ``int`` (integer) data type, and the filtering should only consider VERTices with label 3.

  .. note::
     - Inside/outside of a surface is determined by the direction of the normal vectors. It is considered that normals point towards the outside of surface meshes. This convention can be changed by using ``-s surf.vtk flipNormals``, which will internally flip the direction of the surface normals when tracking/filtering.
     - Closed surfaces are volumes. Open surfaces, and surfaces used with ``2D``, are considered to be sheets that are 2 micrometers thick. The sheet is on the inner side of the mesh, i.e., on the side opposite to the normals. The outer side has no thickness, so points there are outside, no matter how close they are to the mesh. See `How surfaces are checked`_ for details.
     - For fast filtering, Trekker first discretizes the surface meshes onto images. The default discretization resolution is 1, which can be changed by proving a scalar number after the surface file is defined, as in ``-s surf.vtk 0.4 label,3``, where 0.4 will be used to discretize the surface.
     - If the surface is closed, it is possible exclude the interior region, and only apply the rules based on the surface mesh (boundary). This can be done by adding ``2D`` after the file name, as in ``-s surf.vtk 2D label,3``.
     - It is possible change the place of the surface options, e.g. ``-s surf.vtk label,3 0.5 2D`` is same as ``-s surf.vtk 0.5 label,3 2D``.


How surfaces are checked
------------------------

Streamlines are checked one segment at a time, i.e., the line between two consecutive points. For each segment, Trekker finds where it crosses the surface mesh, and on which side of the surface it continues. :doc:`track <../commands/track>`, :doc:`filter <../commands/filter>` and :doc:`harp <../commands/harp>` all use the same checks.

**1. Which points are inside?**

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Surface
     - A point is inside if
   * - Closed
     - it is within the volume that the surface encloses. This is determined using the winding number, which also works when parts of the surface overlap.
   * - Open, or used with ``2D``
     - it is within the sheet, i.e., at most 2 micrometers away from the mesh, on its inner side.

.. figure:: ../figures/sheet.svg
    :width: 100%
    :alt: Sheet of open and 2D surfaces

    The sheet is on the inner side of the mesh, i.e., on the side opposite to the normals. The thickness is exaggerated.

If a surface has both closed and open parts, then each part is checked accordingly. The winding number is only computed for points that are close to the mesh. ``--useFastInsideTest`` replaces it with a faster test for closed surfaces.

**2. Where does a segment cross the surface?**

- Segments that are too far to reach the surface are skipped.
- Otherwise, the triangles near the segment are tested, and the crossing that is closest to the beginning of the segment is used.

**3. Does the segment enter or exit?**

- For closed surfaces, a crossing is an entry only if the streamline is inside 1 micrometer after the crossing, and an exit only if it is outside there. If not, the next crossing is checked. This way, crossings within overlapping or inside out parts of a surface are ignored.
- For open surfaces, and surfaces used with ``2D``, an entry is where the streamline enters the sheet, and an exit is where it leaves the sheet. This is the same for streamlines that come from the outer and the inner side: all streamlines that cross the mesh enter the sheet, and then exit from it.

**4. Where do streamlines end?**

- **stop_at_entry** and **stop_at_exit** place the end point on the edge of the region. This is the mesh for closed surfaces.
- **stop_before_entry**, **stop_before_exit**, **stop_after_entry** and **stop_after_exit** place the end point 1 micrometer before or after the edge, along the streamline. Trekker then checks that the end point is on the correct side.
- **require_end_inside** and **discard_if_ends_inside** only check whether the end point is inside, as explained in the first step. There is no tolerance.

For open surfaces, and surfaces used with ``2D``, the end points are as follows, when a streamline is perpendicular to the mesh. Negative values are on the inner side:

.. list-table::
   :header-rows: 1
   :widths: 28 26 26 20

   * - Rule
     - From the outer side
     - From the inner side
     - End is
   * - **stop_before_entry**
     - 1 micrometer
     - -3 micrometers
     - outside
   * - **stop_at_entry**
     - 0
     - -2 micrometers
     - on the edge
   * - **stop_after_entry**
     - -1 micrometer
     - -1 micrometer
     - inside
   * - **stop_before_exit**
     - -1 micrometer
     - -1 micrometer
     - inside
   * - **stop_at_exit**
     - -2 micrometers
     - 0
     - on the edge
   * - **stop_after_exit**
     - -3 micrometers
     - 1 micrometer
     - outside

When a closed surface is used with ``2D``, streamlines exit right after they pass through the mesh. So **stop_after_exit** places the end point just inside the volume, when the streamline comes from outside of the volume.

**5. Where are the seeds?**

- For closed surfaces, seeds are anywhere within the volume.
- For open surfaces, and surfaces used with ``2D``, `track` places the seeds in the middle of the sheet, i.e., 1 micrometer away from the mesh, on its inner side. `filter` uses the middle of the part of the streamline that is in the sheet.

**Example:** The first command below cuts the streamlines just after they enter a surface. The second command then keeps the streamlines that have an end inside the same surface, i.e., all of them:

.. code-block:: bash

   trekker filter input.vtk -o cut.vtk --seed seed.vtk -p stop_after_entry_A region.vtk
   trekker filter cut.vtk -o output.vtk -p require_end_inside_A region.vtk

Use the **stop_at_entry** and **stop_at_exit** rules carefully. If **stop_at_entry_A** is used in the first command, then the ends are exactly on the surface. Rounding determines on which side they are, so the second command discards some of the streamlines.

.. note::
   There are a few limits of these checks:

   - For closed surfaces, spheres and images, only one entry or exit is considered for each segment when applying the rules. If a segment enters a region and also leaves it, then only the entry is noticed at that segment. Therefore, segments should be shorter than the thickness of the regions.
   - Parts of closed surfaces that are thinner than about 1 micrometer along the streamline can be missed.
   - If a point of a streamline is exactly on a closed surface, then **stop_before_entry** and **stop_after_entry** may discard the streamline. This is rare, unless the streamlines were previously cut at the same surface, e.g., with **stop_at_entry**.
   - Coordinates are stored with float32 precision. At typical brain coordinates, e.g., 50 mm away from the origin, they change in steps of about 4x10\ :sup:`-6` mm. This is much smaller than the 2 micrometer thickness of the sheets, so **require_end_inside** and **discard_if_ends_inside** can be used with open surfaces after **stop_after_entry** or **stop_before_exit**. Rarely, a streamline that is almost parallel to the surface (less than about 0.2 degrees) can end on the wrong side.
   - Files with float16 coordinates, e.g., .trx files that are written with ``--dtype float16``, are not precise enough to check whether streamlines end on a surface.
   - Streamlines that pass within 2 micrometers of the border of an open surface can enter the sheet without crossing the mesh. This is rare.
