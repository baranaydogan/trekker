track
=====

fiber tracker

|

**Usage**

.. code-block:: bash

    ./trekker track <FOD image> [OPTIONS]

|

**Positionals**

- `<FOD image> FILE:FILE ... REQUIRED`
  Input FOD image (.nii, .nii.gz). Trekker supports both symmetric and asymmetric FODs, i.e. spherical harmonics with both even and odd orders.

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-o, --output FILE REQUIRED</td>
           <td style="padding: 8px;">Output tractogram (.trx, .vtk, .tck).</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--saveSeedIndexField</td>
           <td style="padding: 8px;">Save seed indices as tractogram field. Available only for binary vtk output.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-a, --ascii</td>
           <td style="padding: 8px;">Write ASCII output (.vtk only).</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-w, --writeStepSize FLOAT | FILE | FLOAT,FILE</td>
           <td style="padding: 8px;">Because stepSize might be very small, it might not be desirable to save each step of propagation in the output. writeStepSize enables skipping of a number of steps before saving them. This parameter does not change the propagation algorithm; internally Trekker always walks with the specified --stepSize. Default: the distance between the output tracks is 0.5 x the smallest of the FOD voxel dimensions.</td>
       </tr>
   </table>

|

**Parameter images**

Parameters that show FILE as an option can also be images (.nii, .nii.gz), which allows their values to change in space. If both a number and an image are given, e.g. ``--minDataSupport 0.05,support.nii.gz``, the number is used where the image is NaN, and outside of the image. If only an image is given, the default value is used there. Image values that do not work for tracking, e.g. a step size of 0, are replaced in the same way.

The same parameters can also have two or three numbers when superpeaks are used, i.e., with ``--superpeaks`` and ``--superbias``. Parameter images are then not needed. For example:

- ``--minDataSupport 0.001 0.01`` uses 0.001 at the cortex and 0.01 next to deep white matter. Values change linearly with the superbias between them. The default value is used elsewhere, i.e., where the superbias is NaN.
- ``--minDataSupport 0.05 0.001 0.01`` is the same, but 0.05 is used elsewhere.
- ``--minDataSupport 0.05 0.01 0.01`` uses 0.01 everywhere in superficial white matter, and 0.05 elsewhere.

The values are independent for each parameter, e.g., step size does not change with ``--minRadiusOfCurvature``. Values of parameters that are integers are rounded.

|

**Algorithm parameters**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--stepSize FLOAT | FILE | FLOAT,FILE</td>
           <td style="padding: 8px;">Step size. Default=1/40 x the smallest of the FOD voxel dimensions.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--minRadiusOfCurvature FLOAT | FILE | FLOAT,FILE</td>
           <td style="padding: 8px;">Minimum radius of curvature. Default=1/2 x the smallest of the FOD voxel dimensions.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--minDataSupport FLOAT | FILE | FLOAT,FILE</td>
           <td style="padding: 8px;">Threshold for minimum data support. For PTT algorithm this is minimum FOD threshold. Default=0.05.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--dataSupportExponent FLOAT | FILE | FLOAT,FILE</td>
           <td style="padding: 8px;">Data support to the power dataSupportExponent is used for rejection sampling. Default=1.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--orderOfDirections TEXT</td>
           <td style="padding: 8px;">Switches direction of FOD. By default XYZ is assumed (no change). A lower case can be used to switch the direction, e.g., xYZ switches the sign of the first component. The order of components can be changed as well, e.g., yXz switches the sign of the second component while replacing it with the first, at the same time the sign of the last component is also changed.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--dontDiscretizeFod</td>
           <td style="padding: 8px;">Turns off FOD discretization. For faster tracking, Trekker by default will discretize the FOD on a sphere (using 2076 points for symmetric functions and 1004 points for asymmetric functions).</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--runTimeLimit INT</td>
           <td style="padding: 8px;">Sets the maximum allowed duration in minutes for Trekker to continue tracking. Tracking stops when time limit is reached. When tracking stops due to time limit, all the streamlines that are computed so far are written to the disk.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--idleTimeLimit INT</td>
           <td style="padding: 8px;">Sets the maximum allowed duration in minutes from the computation of the last successful streamline, i.e., if no new streamlines were computed within this time, Trekker stops. Default=2.</td>
       </tr>
   </table>

|

**Sampling parameters**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--maxEstInterval INT | FILE | INT,FILE</td>
           <td style="padding: 8px;">For random sampling, an estimate for the maximum posterior probability is needed. If set to n, this estimate is computed at every n^th step. Default=1.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--initMaxEstTrials INT | FILE | INT,FILE</td>
           <td style="padding: 8px;">Number of trials done for the estimation of maximum posterior probability during initialization. Default: 100.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--propMaxEstTrials INT | FILE | INT,FILE</td>
           <td style="padding: 8px;">Number of trials done for the estimation of maximum posterior probability during propagation. Default: 20.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--maxSamplingPerStep INT | FILE | INT,FILE</td>
           <td style="padding: 8px;">Maximum number of random sampling to select an acceptable candidate for propagation. Tracking stops if a suitable candidate cannot be found after this many attempts. Default: 1000.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--useBestAtInit</td>
           <td style="padding: 8px;">If used, during initialization, random sampling is skipped and the candidate that has the largest data support is used for propagation. Default: off.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--useLegacySampling</td>
           <td style="padding: 8px;">If used, during propagation, random sampling will be done using rejection sampling. Default: off.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--samplingQuality INT</td>
           <td style="padding: 8px;">Integer value between 1 and 7 that controls the quality of sampling. Default=2.</td>
       </tr>
   </table>

|

**PTT probe parameters**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--probeLength FLOAT | FILE | FLOAT,FILE</td>
           <td style="padding: 8px;">Length of the probe. Default=1/4 x the smallest of the FOD voxel dimensions.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--probeRadius FLOAT | FILE | FLOAT,FILE</td>
           <td style="padding: 8px;">Radius of the probe. Default=0.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--probeCount INT | FILE | INT,FILE</td>
           <td style="padding: 8px;">probeCount determines the number of parallel lines used to model the cylinder. Default: 1 if probeRadius=0, 4 if probeRadius≠0.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--probeQuality INT | FILE | INT,FILE</td>
           <td style="padding: 8px;">This parameter sets the number of segments to split the cylinder along the length of the probe. Default=4.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--ignoreWeakLinks FLOAT</td>
           <td style="padding: 8px;">If the individual data support (FOD amplitude along the direction of the segment) for any of the points in the probe is lower than what is specified with this parameter, this candidate probe is ignored. Default: 0.</td>
       </tr>
   </table>

|

**Seeding parameters**

.. note::

   When ``--harp`` is used, Trekker ignores ``--seed``, ``--seed_surf_faceDensity``, ``--seed_surf_vertDensity``, ``--seed_surf_fieldDensity`` and ``--seed_surf_useSurfNorm`` options, since the seeds are in the regions of the segmentation.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-s, --seed TEXT ...</td>
           <td style="padding: 8px;">Seed definition.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--discard_seed TEXT ...</td>
           <td style="padding: 8px;">If a seed point falls into this region, it will be discarded. The region can be followed by its options, e.g. <code>surf.vtk 0.5 2D</code>. Repeat <code>--discard_seed</code> to use several regions.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--skipSeed</td>
           <td style="padding: 8px;">Does not output the points that are within seed region.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--seed_trials INT</td>
           <td style="padding: 8px;">Sets the maximum number of attempts to generate streamline from the seed point. Default=1.</td>
       </tr>

       <tr>
           <td style="padding: 8px; font-weight: 500;">--seed_count INT</td>
           <td style="padding: 8px;">Number of streamlines to compute. Seeds are random points in the seed region. Streamlines that are discarded or fail are not counted, so tracking continues until there are enough streamlines, or a time limit is reached.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--seed_density FLOAT</td>
           <td style="padding: 8px;">Density of seeds. If seed is an image, density is the number of seeds per mm^3. For closed surfaces too, density is the number of seeds per mm^3. For open surfaces, and surfaces that are used with 2D, it is the number of seeds per mm^2.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--seed_surf_faceDensity TEXT ...</td>
           <td style="padding: 8px;">Seed density for each face of the input seed surface. Needs a file name and its data type, which can be int or float for binary files, or ascii for text files, e.g. density.txt ascii. Used only for open surfaces, and surfaces that are used with 2D.</td>
       </tr>
       <tr style="background-color: #f2f2f2;"   >
           <td style="padding: 8px; font-weight: 500;">--seed_surf_vertDensity TEXT ...</td>
           <td style="padding: 8px;">Seed density for each vertex of the input seed surface. Needs a file name and its data type, which can be int or float for binary files, or ascii for text files, e.g. density.txt ascii. Used only for open surfaces, and surfaces that are used with 2D.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--seed_surf_fieldDensity TEXT</td>
           <td style="padding: 8px;">The given field in the input seed surface will be used to set seed density. Used only for open surfaces, and surfaces that are used with 2D.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--seed_surf_useSurfNorm</td>
           <td style="padding: 8px;">Surface normals will be used as the initial direction. Used only for open surfaces, and surfaces that are used with 2D.</td>
       </tr>
   </table>

|

**Pathway options**

.. tip::

    - Please check the documentation for `pathways <../guide/pathways.html>`__ for a detailed explanation.

    - For the anatomical constraints that are used with ``--harp``, please refer to the `guide for anatomical constraints <../guide/anatomicalConstraints.html>`__.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-p, --pathway TEXT ...</td>
           <td style="padding: 8px;">Pathway rules.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--minlength FLOAT</td>
           <td style="padding: 8px;">Minimum length of output streamlines. Default=0.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--maxlength FLOAT</td>
           <td style="padding: 8px;">Maximum length of output streamlines. Default=infinite.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--oneSided</td>
           <td style="padding: 8px;">If enabled, tracking is done only towards one direction. Default=OFF.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--stopAtMax</td>
           <td style="padding: 8px;">If used, propagation stops when maxlength is reached, and the streamline is written in the output. By default, streamlines that reach maxlength are discarded.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--inOrder</td>
           <td style="padding: 8px;">If enabled, all pathway requirements are going to be satisfied in the order that they are input to Trekker. If the rules have no side (_A or _B), all of them are used on the same side of the seed.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--useFastInsideTest</td>
           <td style="padding: 8px;">If used, a faster test finds whether points are inside the closed surfaces of the pathway rules, the seed and <code>--harp</code>. By default, the winding number is computed for each point near the surface. Default: off.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--harp FILE</td>
           <td style="padding: 8px;">Whole-brain tractography using the anatomical segmentation created with <a href="../commands/prepHarp.html">prepHarp</a> (.vtk, .nii, .nii.gz). It is used for seeding, for stopping the streamlines, and for discarding the implausible ones using HARP. Seeding options are ignored.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--harp_keep CLASSES</td>
           <td style="padding: 8px;">Selects which streamlines to keep. This is a comma separated list of connections and rules, e.g. <code>LN_GM-RN_GM,trj1</code>. Connections include the parts of the regions, e.g. <code>GM-BS</code> includes <code>LN_GM-BS</code>, and <code>ANY</code> or <code>UNKNOWN</code> can also be used as a region. Other options are <code>plausible</code>, <code>implausible</code> and <code>all</code>. See the <a href="../commands/harp.html">harp</a> command for the names. Default=plausible</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--intracortical</td>
           <td style="padding: 8px;">Performs tractography also within gray matter (GM). Streamlines do not stop when they enter it, but before they exit it. Seeds can also be in this region. Requires <code>--harp</code>.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--cranial</td>
           <td style="padding: 8px;">Performs tractography also outside of the brain (BG), e.g. for cranial nerves. Streamlines do not stop when they enter it, but before they exit it. Seeds can also be in this region. Requires <code>--harp</code>.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--subcortical_deadend</td>
           <td style="padding: 8px;">Streamlines stop before they exit subcortical gray matter (SUB). By default, they can pass through it. Requires <code>--harp</code>.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--abnormality_deadend</td>
           <td style="padding: 8px;">Streamlines stop before they exit abnormality (ABN). By default, they can pass through it. Requires <code>--harp</code>.</td>
       </tr>
   </table>

With ``--harp``, streamlines that are discarded by HARP are not included in ``--seed_count``, so tracking continues until there are enough streamlines that are kept. The report and the .json file show how many were discarded because they are implausible at each HARP level (L1, L2, ...), and how many of them break each rule. Streamlines can break several rules, so the rules can add up to more than the level. Most of the streamlines that enter CSF (rule 2) or end in white matter (rule 3) are discarded before they are complete. Streamlines that are shorter than ``--minlength`` are usually counted only as too short. Streamlines that enter CSF or end in white matter are always discarded, so they are counted as "Reached discard region" and "Required region not found" if ``--harp_keep`` includes their rule. "Required region not found" also includes the streamlines with an end that is not in any region, e.g. in a gap between surfaces. Plausible streamlines that are not selected with ``--harp_keep`` are counted separately (unkeep):

.. code-block:: bash

    # Prepare the segmentation
    ./trekker prepHarp freesurfer/subject harp_L2.vtk

    # Compute 10000 plausible streamlines
    ./trekker track FOD.nii.gz --output plausible.trx --seed_count 10000 --harp harp_L2.vtk

    # Compute 10000 streamlines that connect the left and right gray matter
    ./trekker track FOD.nii.gz --output commissural.trx --seed_count 10000 --harp harp_L2.vtk --harp_keep LN_GM-RN_GM

    # Use only the anatomical constraints, without discarding the implausible streamlines
    ./trekker track FOD.nii.gz --output all.trx --seed_count 10000 --harp harp_L2.vtk --harp_keep all

``--intracortical``, ``--cranial``, ``--subcortical_deadend`` and ``--abnormality_deadend`` give an error if the segmentation does not have their region.

.. note::

    When the selected classes are rare, tracking can stop before ``--seed_count`` is reached, because no streamline is kept within the time set with ``--idleTimeLimit``.

|

**Faster tracking**

Two options make tracking faster. They can be used together or separately, with any pathway rule and tracking parameter:

- ``--useCuda`` propagates the streamlines on an NVIDIA GPU. Pathway rules are still checked on the CPU, so the number of threads also matters.
- ``--useFastInsideTest`` makes the checks faster when there are closed surfaces in the pathway rules, the seed or ``--harp``. It can also be used without a GPU, and with the :doc:`filter` and :doc:`harp` commands.

.. code-block:: bash

    # Compute 1 million plausible streamlines
    ./trekker track FOD.nii.gz \
              --output plausible.trx \
              --seed_count 1000000 \
              --harp harp_L2.vtk \
              --minlength 10 \
              --maxlength 250 \
              --useCuda \
              --useFastInsideTest

As an example, the command above was tested with a Human Connectome Project subject, on a computer with an RTX 3090 GPU and a CPU with 24 threads. The number of streamlines computed per second, without the time for reading the input files, was:

.. list-table::
    :header-rows: 1

    * - Options
      - Streamlines per second
      - Gain
    * - (none)
      - 1050
      - 1x
    * - ``--useCuda``
      - 6100
      - 6x
    * - ``--useCuda --useFastInsideTest``
      - 26300
      - 25x

.. note::

    - ``--useCuda`` requires an executable that was built with CUDA support, see the `Readme <https://github.com/dmritrekker/trekker/tree/main>`__ file. Otherwise, or if there is no GPU that can be used, Trekker gives an error.

    - The whole FOD image is copied to the GPU. This uses about 4 GB for a whole brain with 1.25 mm voxels, and tracking is fastest if about 3 GB more is free. Otherwise, a slower mode that needs less memory is used.

    - Tracking on the GPU is slower with parameters that are images or have several values, asymmetric FODs, ``--dontDiscretizeFod``, a ``--probeCount`` other than 1 (e.g., when ``--probeRadius`` is used), ``--useBestAtInit``, ``--useLegacySampling``, and seeds that have directions.

    - Preparations take the same time with a GPU, so the gain is small when there are only a few streamlines.

|

**Superficial fiber tracking options (experimental)**

The two options must be used together. Both images can be created with the :doc:`prepSuperpeaks` command. Superpeaks are used only where the superbias is not NaN. Elsewhere, e.g., in deep white matter, tracking works as usual. See *Parameter images* above for how to change the tracking parameters in superficial white matter.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--superpeaks FILE</td>
           <td style="padding: 8px;">Superpeaks image for superficial fiber tracking, e.g., created with prepSuperpeaks (.nii, .nii.gz). Only the directions of the peaks are used, not their lengths. Requires --superbias.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--superbias FILE</td>
           <td style="padding: 8px;">Superbias image with values between 0 and 1 (.nii, .nii.gz). It sets how much the superpeaks are used at each voxel. 0: only the FOD is used, 1: only the superpeaks are used. Superpeaks are not used where it is NaN. Parameters that can be images can also have two values, which are used where superbias is 1 (at the cortex) and 0 (next to deep white matter), and change linearly between them, e.g., --minDataSupport 0.001 0.01. If there are three values, the first one is used where superbias is NaN.</td>
       </tr>
   </table>

|

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--report</td>
           <td style="padding: 8px;">Also writes a report for quality control (.html), next to the output with the same name. This is the same report that the <a href="../commands/report.html">report</a> command writes. With a <code>--harp</code> surface, it also shows the cortex and subcortex.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--useCuda</td>
           <td style="padding: 8px;">If used, tracking is done on an NVIDIA GPU, which is much faster when there are many streamlines. Pathway rules are still checked on the CPU. Available only if Trekker was built with CUDA. Default: off.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet", "fatal", "error", "warn", "info", and "debug". Default=info.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file.</td>
       </tr>
   </table>


|

**References**

Please cite [Aydogan2021]_, which provides a detailed explanation of the algorithm and the results obtained from extensive experiments. A precursory abstract was initially published during ISMRM 2019, Montreal [Aydogan2019]_, which can additionally be cited.

.. [Aydogan2021] `Aydogan D.B., Shi Y., "Parallel transport tractography", in IEEE Transactions on Medical Imaging, vol. 40, no. 2, pp. 635-647, Feb. 2021, doi: 10.1109/TMI.2020.3034038. <https://ieeexplore.ieee.org/abstract/document/9239977/>`__

.. [Aydogan2019] `Aydogan D.B., Shi Y., "A novel fiber tracking algorithm using parallel transport frames", Proceedings of the 27th Annual Meeting of the International Society of Magnetic Resonance in Medicine (ISMRM) 2019 <https://www.researchgate.net/publication/336847169_A_novel_fiber-tracking_algorithm_using_parallel_transport_frames>`__
