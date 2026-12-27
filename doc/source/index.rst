Trekker
=======

.. note::

    December 2026

    **UPDATE:** Trekker v1.0.0 is now out! Please see the release notes below for the new commands and the changes.

    - **Anatomical constraints**: Whole-brain tractography can use an anatomical segmentation as an experimental feature, with the ``--harp`` option of `track`. See the `guide <guide/anatomicalConstraints.html>`__ for more details.

      The segmentation can be a surface mesh or an image. There are extended options to the conventional ACT framework.

        - **Intracortical tracking:** Streamlines can be seeded and propagated within the gray matter, enabling detailed mapping of intracortical connectivity.
        - **Cranial tracking:** Tracking can extend into cranial regions, enabling cranial nerve tracking.
        - **Track through subcortex:** or optionally treat subcortical regions as deadends.
    
    - **Tracking on the GPU**: `track` can use NVIDIA GPUs with the ``--useCuda`` option. See :doc:`track <commands/track>` for details.

    - **Purifibre**: We now moved `purifibre` under Trekker as a new command to remove spurious streamlines from tractograms.

    - **Output log for fiber tracking**: `track` now saves a json sidecar for logging purposes.

    Scroll below for a list of other changes.


.. figure:: figures/whole_brain.svg
    :width: 100%
    :alt: Whole-brain tractogram made with Trekker

    Whole-brain tractogram of the Human Connectome Project (HCP) subject 100307, made with Trekker

Trekker offers state-of-the-art tractography tools to study the structural connectivity of the brain. Trekker aims to improve fiber tracking pipelines by offering features like:

- **Well-organized, clean, probabilistic streamline tractography** using the parallel transport tractography (PTT) algorithm.
- A comprehensive set of **tractogram filtering** options, including support for anatomical constraints using surface meshes.
- Compatibility with **.vtk** format, to enable the use of powerful third-party 3D rendering software, such as `Paraview <https://www.paraview.org/>`__, for easy and high-quality visualizations.
- Support for asymmetric FODs, providing greater flexibility in fiber tracking.
- Several features designed for high-performance computing (HPC), including multithreading, tracking on NVIDIA GPUs, time-limited tracking, and a user-friendly command line interface.
- Since 2017, algorithms and pipelines based on Trekker have earned awards in every international tractography competition, each featuring different themes.


.. seealso::

    🏆 **Awards and Recognitions**

    Tractography pipelines based on Trekker have earned awards in every international tractography challenge since 2017. Click `here <about/awards.html>`__ to learn more about Trekker's awards.



Installation
------------

Option 1: Stand-alone executables
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Download the appropriate stand-alone executable for your operating system:

*   **Linux:** :download:`linux_binary.zip <https://github.com/dmritrekker/trekker/releases/download/v1.0.0/linux_binary.zip>`
*   **macOS:** :download:`macOS-universal_binary.zip <https://github.com/dmritrekker/trekker/releases/download/v1.0.0/macOS-universal_binary.zip>`
*   **Windows:** :download:`windows_binary.zip <https://github.com/dmritrekker/trekker/releases/download/v1.0.0/windows_binary.zip>`

After downloading and extracting the archive, you can run the executable.

These executables do not have GPU support. To use the ``--useCuda`` option, build Trekker from source.

**Testing:**

- Download and extract the datasets and scripts we prepared for testing by clicking here, `tests.zip <https://github.com/dmritrekker/trekker/releases/download/v1.0.0/tests.zip>`_.
- Copy paste your executable under the ``testScripts`` folder.
- Run the provided test script for your operating system.


**Troubleshooting:** 

- *permission denied error*: If you encounter this when trying to run the executable on Linux or macOS, open a terminal, navigate to the directory where you extracted the file, and run the following command:

.. code-block:: bash

    chmod +x <executable name>

Replace ``<executable name>`` with the actual name of the executable file (e.g., ``trekker_linux`` or ``trekker_macOS``).  Then, try running the executable again.

- *macOS errors related to llvm and libomp*: If you encounter errors related to missing OpenMP or libomp, please see the provided test script for macOS in this `link <https://github.com/dmritrekker/trekker/blob/main/tests/testScripts/test_macOS.sh>`_, which gives an example for how to set these paths and install dependencies if needed.



Option 2: Building from source
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Trekker is natively supported on Linux, Windows, and macOS. Trekker can be installed with a minimal set of standard development tools.

For detailed instructions to build from source, please check the `Readme <https://github.com/dmritrekker/trekker/tree/main>`_ file in GitHub.

Shortly, if your system has CMake (min version 3.15), OpenMP, and a modern compiler, the following should be sufficient for compilation.

*Note*: clang-v19 is known NOT to work with this version of Trekker due to a conflict with an internal dependency. Please use clang-v18 instead.

**Step 1: Download the Source Code**

.. code-block:: bash

   git clone https://github.com/dmritrekker/trekker.git

**Step 2: Modify and run the build script**

- **For Linux:** Edit ``build_linux.sh``
- **For Windows:** Edit ``build_win.bat``
- **For macOS:** Edit ``build_macOS.sh``

To use NVIDIA GPUs for tracking, build with CUDA support as explained in the Readme file. This is off by default.



Usage
-----

New to Trekker? Start with the :doc:`guide/quickstart`, which uses a small dataset. If something does not work, see :doc:`guide/troubleshooting`.

Simply run ``trekker`` on the terminal. This will display help and the commands, which are listed below:

.. raw:: html


   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Command</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/addColor.html">addColor</a></strong></td>
           <td style="padding: 8px;">Adds colors to streamlines (.trx and .vtk output).</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/convert.html">convert</a></strong></td>
           <td style="padding: 8px;">Converts tractogram, surface mesh and image file formats.</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/derivative.html">derivative</a></strong></td>
           <td style="padding: 8px;">Directional derivatives of structural connectivity.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/diff.html">diff</a></strong></td>
           <td style="padding: 8px;">Finds the differences between two tractograms or two surface meshes.</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/dMRI.html">dMRI</a></strong></td>
           <td style="padding: 8px;">dMRI commands</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/fieldExport.html">fieldExport</a></strong></td>
           <td style="padding: 8px;">Exports fields from a tractogram (.trx, .vtk) or a surface mesh (.vtk).</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/fieldImport.html">fieldImport</a></strong></td>
           <td style="padding: 8px;">Adds a new field to a tractogram (.trx, .vtk) or a surface mesh (.vtk) with values read from a file.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/fieldRemove.html">fieldRemove</a></strong></td>
           <td style="padding: 8px;">Removes a field from a tractogram (.trx, .vtk) or a surface mesh (.vtk).</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/filter.html">filter</a></strong></td>
           <td style="padding: 8px;">Trekker employs an intuitive set of pathway rules to filter tractograms. The rules can be specified with surface meshes, as well as with spheres, image masks and partial volume fractions.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/harp.html">harp</a></strong></td>
           <td style="padding: 8px;">Labels streamlines based on their end points and trajectories, e.g., to find implausible streamlines.</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/image.html">image</a></strong></td>
           <td style="padding: 8px;">Image commands, e.g., for resampling images and mapping image values on tractograms and surface meshes.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/info.html">info</a></strong></td>
           <td style="padding: 8px;">Displays information about input file.</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/merge.html">merge</a></strong></td>
           <td style="padding: 8px;">Merges tractograms or surface meshes.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/prepHarp.html">prepHarp</a></strong></td>
           <td style="padding: 8px;">Prepares the anatomical segmentation for HARP (experimental).</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/prepSuperpeaks.html">prepSuperpeaks</a></strong></td>
           <td style="padding: 8px;">Generates surface based priors for superficial fiber tracking (experimental).</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/purifibre.html">purifibre</a></strong></td>
           <td style="padding: 8px;">Removes spurious streamlines from tractograms</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/report.html">report</a></strong></td>
           <td style="padding: 8px;">Writes a report for the quality control of a tractogram.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/resample.html">resample</a></strong></td>
           <td style="padding: 8px;">Resamples streamlines in a tractogram.</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/select.html">select</a></strong></td>
           <td style="padding: 8px;">Selects streamlines from a tractogram.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/surface.html">surface</a></strong></td>
           <td style="padding: 8px;">Surface mesh commands.</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/track.html">track</a></strong></td>
           <td style="padding: 8px;">Performs fiber tracking using parallel transport tractography (PTT) algorithm. PTT excels in reconstructing geometrically smooth and topographically organized fiber bundles.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px;"><strong><a href="commands/track2img.html">track2img</a></strong></td>
           <td style="padding: 8px;">Maps tractogram features on an image.</td>
       </tr>
       <tr>
           <td style="padding: 8px;"><strong><a href="commands/track2surf.html">track2surf</a></strong></td>
           <td style="padding: 8px;">Maps tractogram features on a surface.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; border-bottom: 1px solid #000;"><strong><a href="commands/transform.html">transform</a></strong></td>
           <td style="padding: 8px; border-bottom: 1px solid #000;">Applies a transform on a tractogram or a surface mesh.</td>
       </tr>
   </table>



Examples
--------

**Fiber tracking example:**

.. code-block:: bash

   ./trekker track \
             FOD.nii.gz \
             --seed WHITE_MATTER_SURFACE.gii 2D \
             --seed_surf_useSurfNorm \
             --seed_count 100000 \
             --pathway discard_if_ends_inside WHITE_MATTER.nii.gz \
             --pathway discard_if_enters CSF.nii.gz \
             --minlength 20 \
             --maxlength 300 \
             --output OUT_TRACK.vtk

**Fiber filtering example:**

.. code-block:: bash

   # You can use the --seed option when filtering too. This keeps the streamlines with an end in the thalamus.
   ./trekker filter \
             INP_TRACK.vtk \
             --seed WHITE_MATTER_SURFACE.gii \
             --pathway require_end_inside_A LEFT_THAL.nii.gz \
             --output OUT_TRACK.vtk


Release notes for Trekker-v1.0.0
--------------------------------
December 2026

This is the first full release after the release candidates.

    - **New feature 1 - Surface and image commands**: The new :doc:`surface <commands/surface>` and :doc:`image <commands/image>` commands have tools to process surface meshes and images, e.g., remeshing, smoothing, cropping, resampling, and mapping values between images and surface meshes.

    - **New feature 2 - HARP**: The new :doc:`harp <commands/harp>` command labels streamlines based on their end points and trajectories, which can be used to find implausible streamlines. The labels can be used with the new ``--label`` option of `select`.

    - **New feature 3 - Superficial fiber tracking (experimental)**: The new :doc:`prepSuperpeaks <commands/prepSuperpeaks>` command prepares surface based priors from a Freesurfer folder. These are used with the ``--superpeaks`` and ``--superbias`` options of `track`, which can also change the tracking parameters between the cortex and deep white matter, e.g., ``--minDataSupport 0.001 0.01``.

    - **New feature 4 - Directional derivatives**: The new :doc:`derivative <commands/derivative>` command computes directional derivatives of structural connectivity.

    - **New feature 5 - TRX**: Tractograms can be read and written in .trx format. Points are written with float32 numbers. Smaller files with float16 numbers can be created with the ``--dtype`` option of `convert`, but these are less precise.

    - **New feature 6 - Parameter images**: Tracking parameters, such as ``--minDataSupport`` and ``--minRadiusOfCurvature``, can be images, which allows their values to change in space. See :doc:`track <commands/track>` for details.

    - **New feature 7 - Tracking on the GPU**: `track` can propagate the streamlines on an NVIDIA GPU with the ``--useCuda`` option. It works with all pathway rules and tracking parameters, and requires a build with CUDA support.

    - **New feature 8 - Reports**: The new :doc:`report <commands/report>` command writes a report for the quality control of a tractogram, which opens in a web browser. It has statistics, HARP categories, density images and 3D views. `track` and `filter` can also write it, with their ``--report`` option.

    - **Improvement 1**: `filter` can crop streamlines and discard the implausible ones, using a segmentation created with :doc:`prepHarp <commands/prepHarp>`. See the ``--harp`` option.

    - **Improvement 2**: `convert`, `diff`, `fieldExport`, `fieldImport`, `fieldRemove`, `merge` and `transform` also work with surface meshes. `convert` also works with images.

    - **Improvement 3**: The ``--weights`` option of `track2img` works with the `segmentLength` and `DEC_segmentLength` features.

    - **Improvement 4**: Regions that are given with ``--discard_seed`` can be followed by options, e.g., ``surf.vtk 0.5 2D``.

    - **Improvement 5**: Commands return a non-zero exit code when there is an error.

    - **Improvement 6**: Added many automatic checks to the test scripts.

    - **Improvement 7**: The new ``--useFastInsideTest`` option of `track`, `filter` and `harp` finds faster whether points are inside closed surfaces.

    - **Bug fix 1**: Linear interpolation is now correct on the last slices of images. Values within two voxels before the first slices are also fixed.

    - **Bug fix 2**: Files that are used as an input can't be overwritten by the output of the same command.

    - **Bug fix 3**: Headers of .tck files are now compatible with NiBabel.

    - **Bug fix 4**: `filter` no longer discards streamlines that already end where a `stop_after_entry` or `stop_after_exit` rule would stop them, e.g., when the output of `track` is filtered with the same rules.

    - **Bug fix 5**: Crossing angles and directions written by `track2surf` no longer change slightly each time the command is run. When a streamline crosses a triangle several times, the first crossing is used.

    - **Bug fix 6**: `track` no longer writes the last point twice when ``--stopAtMax`` is used. `filter` now also works correctly with streamlines that have repeated points, which were considered to enter all spheres.

    - **Bug fix 7**: Gluing two surface meshes with `merge` now connects the boundaries with the shortest bridge. Previously, the bridge could be skewed when the vertices of the boundaries were spaced differently.

    - **Bug fix 8**: Rules with closed surfaces now check that streamlines are really inside after they enter, and outside after they exit. Previously, `track` could stop where parts of a surface overlap or are inside out, and `filter` then discarded these streamlines when the same rules were used.

    - **Bug fix 9**: `filter` no longer cuts streamlines down to their part in gray matter or the background when ``--harp`` is used with ``--intracortical`` or ``--cranial``, if they also pass through other regions where seeds are allowed. ``--seed_trials`` now also tries another seed if the streamline is discarded by the rules of HARP, and its default is 100 with ``--harp``.

    - **Bug fix 10**: The closest crossing between a streamline and a surface is now always found. Previously, large triangles could hide a closer crossing, so thin parts of a surface could be missed in one direction.

    - **Bug fix 11**: ``require_end_inside`` and ``discard_if_ends_inside`` rules now check the ends strictly. Previously, ends that are up to 0.1 micrometers outside of the region were also considered to be inside. The ends made by ``stop_at_entry`` and ``stop_at_exit`` are on the border, so they may not be inside the region. Use ``stop_after_entry`` or ``stop_before_exit`` if the ends need to be inside.

    - **Bug fix 12**: `filter` no longer discards streamlines depending on the direction of their points when a seed is used with a ``require_end_inside_A`` or ``require_end_inside_B`` rule, and no other rule tells which end is on which side.

    - **Bug fix 13**: Discard rules with a side, e.g. ``discard_if_enters_B``, are no longer used for the other side when they are combined with require or stop rules. Previously, `track` and `filter` could discard all the streamlines when the same region was used for side A and side B, and the result depended on the order of the rules. Some filters can therefore keep more streamlines than before.

    - **Bug fix 14**: Streamlines that cross an open surface, or a surface that is used with ``2D``, are now always found. Previously, some of those that crossed from the inner to the outer side were missed, so they were not kept by ``require_entry``, and `track` did not always stop or discard them. Rules about exits now also use the point where streamlines leave these surfaces, instead of the next point of the streamline.

    - **Bug fix 15**: Fixed a rare crash of `track` with asymmetric FODs, when ``--probeCount`` is larger than 1 and the probe radius is as large as the radius of curvature.

    - **Bug fix 16**: `filter` now tries other seeds, up to ``--seed_trials``, when ``--oneSided`` is used and a streamline does not follow the rules in either direction. Previously, only the first seed was tried, so some streamlines were randomly discarded.

    - **Changed 1:** `img2track` is now ``image map2track``.

    - **Changed 2:** The file for the ``--selection`` option of `select` must have uint8 values. It was read as float32 before.

    - **Changed 3:** `prepXact` and the ``--xact`` option of `track`, which were in the release candidates, are replaced with :doc:`prepHarp <commands/prepHarp>` and ``--harp``. The other options are now ``--intracortical``, ``--cranial``, ``--subcortical_deadend`` and ``--abnormality_deadend``. Implausible streamlines are discarded by default. To keep them, use ``--harp_keep all``.

    - **Changed 4:** Open surfaces, and surfaces that are used with ``2D``, are now 2 micrometers thick, on the inner side of the mesh. The thickness was 10\ :sup:`-6` mm, which is smaller than the precision of the coordinates. ``stop_after_entry``, ``stop_before_exit`` and ``discard_if_ends_inside`` can now be used with these surfaces, and ``require_end_inside`` is reliable after these stop rules. Seeds are placed in the middle, i.e., 1 micrometer below the surface. Closed surfaces have not changed. See :doc:`pathways <guide/pathways>`.


Release notes for Trekker-v1.0.0-rc6
------------------------------------
November 25\ :sup:`th`, 2025

    - **New feature 1 - XACT**: We introduced eXtended Anatomically Constrained Tractography (XACT) for whole-brain tractography using surface meshes. This feature leverages surface meshes as anatomical constraints together with extended options to the conventional ACT.

    - **New feature 2 - Purifibre**: We now moved `purifibre` under Trekker as a new command to remove spurious streamlines from tractograms. The original `purifibre` repository is now deprecated, as the functionality has been integrated into nibrary and Trekker. The legacy repository can be found here: https://github.com/baranaydogan/purifibre.
    
    - **New feature 3 - Json sidecar**: `track` now saves a json sidecar for logging purposes. This allows store metadata and parameters associated with tractograms in a structured format. This was a previously available that had to wait for a major refactoring.
    
    - **Improvement 1**: More robust handling of ASCII vtk formatted tractograms across different platforms.
    
    - **Improvement 2**: Better handling of stop rules when used with image masks/pvf tracking.
    
    - **Improvement 3**: `discard_if_ends_inside` option now does not require a side defition when a seed is not provided.
    
    - **Bug fix 1**: Improvement 2 fixed an issue where there was a discrepancy with `track` and `filter`. This is now largely resolved. A small difference (few streamlines in a million) may still exist for edge cases.


Release notes for Trekker-v1.0.0-rc5
------------------------------------
June 30\ :sup:`th`, 2025

    - **Bug fix 1**: Fixed a minor issue with preloaded tractogram reading.
    
    - **Improvement 1**: Switched to glib based Linux executable.

Release notes for Trekker-v1.0.0-rc4
------------------------------------
June 12\ :sup:`th`, 2025

    - **Bug fix 1**: Fixed an issue related to duplicate end points when using stop rules with filtering.

    - **Improvement 1**: Better estimation of available threads in high-performance computing (HPC) platforms.

    - **Improvement 2**: Implemented sequential reading and writing of streamlines, which is included nearly in all tractogram related functions. This new memory friendly approach better supports working with large tractograms, particularly in HPC environments.

    - **Improvement 3**: `info` shows the histogram of streamline lengths for tractogram inputs.

    - **Improvement 4**: `merge` can now combine or exclude multiple tractograms defined using wildcards.
    
    - **Improvement 5**: Upgraded to nibrary-v0.4.0

    - **Dropped feature 1:** Checking of duplicate streamlines during `merge` was removed. The same can be done later by using `diff`.

    - **Dropped feature 2:** Removed `--saveUncropped` option from `filter`. Similar can be done using a combination of `diff` and `filter`'s `--saveDiscarded` option.


Release notes for Trekker-v1.0.0-rc3
------------------------------------
February 3\ :sup:`th`, 2025

    - **New feature:** `track` can now save seed indices as a vtk field.

    - **Bug fix 1**: Fixed an issue when stopping rule was ignored when a seed was placed on edges.

    - **Bug fix 2**: Fixed an issue with segment surface intersection.
    
    - **Bug fix 3**: `select` indexing fixed.
    
    - **Bug fix 4**: Fixed an issue preventing streamline truncation at max length in some cases.

    - **Bug fix 5**: Fixed MacOS support.

    - **Bug fix 6**: Fixed Windows support.

    - **Bug fix 7**: `tran_shi_2015` model no more gets stuck when running.

    - **Improvement 1**: Added stricter pathway rule validation for `track` and `filter`.

    - **Improvement 2**: In `filter`, changed option name `--seedTrials` to `--seed_trials` to be consistent with `track`. Also added `--output, -o` option for the same reason.

    - **Improvement 3**: Seedless filtering now works independent from online filtering and it works faster.

    - **Improvement 4**: Upgraded to CLI11-v2.4.2

    - **Improvement 5**: Provided stand-alone executables for macOS and Windows.

    - **Improvement 6**: Provided basic test routines.


Release notes for Trekker-v1.0.0-rc2
------------------------------------
December 19\ :sup:`th`, 2024

    - **Bug fix 1**: Fixed a bug which prevented using negative labels for selecting surface ROIs.

    - **Bug fix 2**: Fixed a bug in `track2surf` that was introduced as a result of the major updates in rc1, which led to the saving of wrong field information for mapped streamlines on surface meshes.

    - **Improvement 1**: Added a new command `info`, which prints basic information about input files.

    - **Improvement 2**: Added a new command `dMRI recon tran_shi_2015`, which fits dMRI data onto a compartment model proposed in [TranShi2015]_.

    - **Improvement 3**: Added option to flip surface normals when defining pathway rules.

    - **Improvement 4**: Added option to use only the surface boundary when the provided mesh is closed for defining pathway rules.

    - **Improvement 5**: (*As a solution to the nibrary issue submitted by Xi Zhu*) Added option to use ascii (text) files for defining seed density for fiber tracking with surface-based seeding.

    - **Improvement 6**: Random seeds are now sampled using an approach based on cumulative distribution function instead of rejection sampling.


Release notes for Trekker-v1.0.0-rc1
------------------------------------
August 6\ :sup:`th`, 2024

    - **Bug fix 1**: Fixed a bug in `track` where streamlines were not stopped as expected when a pathway rule was set. This issue occurred because `track` allowed stop options unsupported by nibrary. The fix involved providing nibrary with the necessary stopping features during tracking.
    
    - **Bug fix 2**: (*Thanks to John Kruper for spotting this one!*) Fixed a bug in `track` related to the computation of data support in parallel transport tracking. Previously, the contribution from the last part of the probe was reused as the first part's contribution in the next iteration to speed up computation. This fix ensures the data support contribution is computed only once for the first part and reused for other candidate probes. Although this bug has existed since v0.5, it should not significantly affect results with default probe quality (4) and length (0.25 x voxel size). However, it may impact streamlines computed with longer probe lengths and lower quality probes.

    - **Bug fix 3**: Fixed a bug affecting both `track` and `filter`, where streamlines were not following the `require_end_inside` rule. The issue occured because this rule was commented out during a part of the development, and it was forgotten to be restored.
    
    - **Improvement 1**: Reorganized the code to harmonize the handling of segment-surface interactions.

    - **Improvement 2**: Switched to the *double* datatype in certain functions to better manage edge cases.

    With the beta release (May 21\ :sup:`st`, 2024), Trekker has gone through significant changes:

    - Powered by `nibrary <https://github.com/nibrary/nibrary>`_, Trekker now features:
        - Support for surface based tracking and filtering
        - Advanced pathway rules for filtering streamlines
        - Subcommands to perform various tractogram operations
        - Improved command line interface
    - While the core fiber tracking algorithm (PTT) works the same, the new version of Trekker is not compatible with the previous versions due to the above changes.
        - *Remark:* Your previous code (script) written for earlier versions of Trekker need to be modified to work with the latest version.
    - Some existing features in earlier versions of Trekker are currently missing in the latest version:
        - Windows compatibility
        - Python and Matlab support
        - Exporting of a `.json` formatted tracking report

    Enjoy the new Trekker!

    ..
        December 19\ :sup:`th`, 2024

        **UPDATE:** Trekker v1.0.0-rc2 now out! See below for a list of major changes.

        August 19\ :sup:`th`, 2024

        **UPDATE:** We are excited to announce the first release candidate. Trekker v1.0.0-rc1 includes bug fixes and improvements, particularly in surface handling. See below for a list of major changes.

        May 21\ :sup:`st`, 2024

        **MAJOR UPDATE!** We are excited to announce the release of Trekker v1.0 beta, now available for testing.

        This version includes significant changes and improvements.

        - Powered by `nibrary <https://github.com/nibrary/nibrary>`_, Trekker now features:
            - Support for surface based tracking and filtering
            - Advanced pathway rules for filtering streamlines
            - Subcommands to perform various tractogram operations
            - Improved command line interface
        - While the core fiber tracking algorithm (PTT) works the same, the new version of Trekker is not compatible with the previous versions due to the above changes.
            - *Remark:* Your previous code (script) written for earlier versions of Trekker need to be modified to work with the latest version.
        - Some existing features in earlier versions of Trekker are currently missing in the latest version:
            - Windows compatibility
            - Python and Matlab support
            - Exporting of a `.json` formatted tracking report

        Enjoy the new Trekker!

------------

.. toctree::
   :maxdepth: 2
   :caption: Guide
   :hidden:

   guide/quickstart.rst
   guide/tutorial.rst
   guide/FOD.rst
   guide/pathways.rst
   guide/anatomicalConstraints.rst
   guide/troubleshooting.rst



.. toctree::
   :maxdepth: 2
   :caption: Commands
   :hidden:

   commands/addColor.rst
   commands/convert.rst
   commands/derivative.rst
   commands/diff.rst
   commands/dMRI.rst
   commands/fieldExport.rst
   commands/fieldImport.rst
   commands/fieldRemove.rst
   commands/filter.rst
   commands/harp.rst
   commands/image.rst
   commands/info.rst
   commands/merge.rst
   commands/prepHarp.rst
   commands/prepSuperpeaks.rst
   commands/purifibre.rst
   commands/report.rst
   commands/resample.rst
   commands/select.rst
   commands/surface.rst
   commands/track.rst
   commands/track2img.rst
   commands/track2surf.rst
   commands/transform.rst


.. toctree::
   :maxdepth: 2
   :caption: About
   :hidden:

   about/awards
   about/licenseAndWarranty
   about/acknowledgements
   about/contact
