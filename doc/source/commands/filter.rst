filter
======

filters tractograms

|

**Usage**

.. code-block:: bash

    ./trekker filter [OPTIONS] <input tractogram>

|

**Positionals**

- `<input tractogram> FILE REQUIRED`
  Input tractogram (.trx, .vtk, .tck, .trk)

|

.. tip::

    Please check the documentation for `pathways <../guide/pathways.html>`__ for a detailed explanation.
    
|   

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-o,--output FILE REQUIRED</td>
           <td style="padding: 8px;">Output tractogram (.trx, .vtk, .tck)</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-p, --pathway TEXT ...</td>
           <td style="padding: 8px;">Pathway rule.</td>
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
           <td style="padding: 8px; font-weight: 500;">--minlength FLOAT</td>
           <td style="padding: 8px;">Minimum length of the tracks. Default=0.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--maxlength FLOAT</td>
           <td style="padding: 8px;">Maximum length of the tracks. Default=infinite.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--stopAtMax</td>
           <td style="padding: 8px;">If used, propagation stops when maxlength is reached, and the streamline is written in the output. By default, streamlines that reach maxlength are discarded. Requires a seed.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--oneSided</td>
           <td style="padding: 8px;">If enabled, tracking is done only towards one direction.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--skipSeed</td>
           <td style="padding: 8px;">Does not output the points that are within the seed region.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--seed_trials INT</td>
           <td style="padding: 8px;">Number of random trials for assigning seed. With <code>--harp</code>, another seed is also tried if the result is implausible. Default: 100 with <code>--harp</code>, 0 otherwise.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--inOrder</td>
           <td style="padding: 8px;">If enabled, all pathway requirements are going to be satisfied in the order that they are given. If the rules have no side (_A or _B), all of them are used on the same side of the seed.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--useFastInsideTest</td>
           <td style="padding: 8px;">If used, a faster test finds whether points are inside the closed surfaces of the pathway rules, the seed and <code>--harp</code>. By default, the winding number is computed for each point near the surface. Default: off.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--harp FILE</td>
           <td style="padding: 8px;">Anatomical segmentation created with <a href="../commands/prepHarp.html">prepHarp</a> (.vtk, .nii, .nii.gz). Streamlines are cropped so that they end in the regions of the segmentation, and the implausible ones are discarded using HARP. Can not be used together with <code>--seed</code>.</td>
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
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--maxOut INT</td>
           <td style="padding: 8px;">Maximum number of output streamlines.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--saveDiscarded TEXT</td>
           <td style="padding: 8px;">Path for saving discarded streamlines. They are not cropped.</td>
       </tr>
   </table>

|

**Filtering with HARP**

With ``--harp``, streamlines are first cropped so that they end in the regions of the segmentation, and then implausible ones are discarded based on their end points and trajectories:

.. code-block:: bash

    # Prepare the segmentation
    ./trekker prepHarp freesurfer/subject harp_L2.vtk

    # Keep only the plausible streamlines
    ./trekker filter tractogram.tck --output plausible.trx --harp harp_L2.vtk

    # Keep only the streamlines that connect the left and right gray matter
    ./trekker filter tractogram.tck --output commissural.trx --harp harp_L2.vtk --harp_keep LN_GM-RN_GM

    # Only crop the streamlines, and keep the implausible ones too
    ./trekker filter tractogram.tck --output cropped.trx --harp harp_L2.vtk --harp_keep all

By default, streamlines are cropped where they first enter gray matter or the background, on both sides of a random point in white matter, subcortex, brain stem or abnormality. The ones that enter cerebrospinal fluid, or do not reach a region where streamlines can end, are discarded, also with ``--harp_keep all``. This can be changed with ``--intracortical``, ``--cranial``, ``--subcortical_deadend`` and ``--abnormality_deadend``, which give an error if the segmentation does not have their region. With these options, the random point is picked in the regions that streamlines can not exit, e.g. gray matter with ``--intracortical``, only if there is no other place for it. What is left of a streamline can depend on this point, so another one is tried if the result is implausible, up to ``--seed_trials`` times. See the `guide for anatomical constraints <../guide/anatomicalConstraints.html>`__ for details.

The report shows how many streamlines were discarded because they are implausible at each HARP level (L1, L2, ...), and how many of them break each rule. Streamlines can break several rules, so the rules can add up to more than the level. Plausible streamlines that are not selected with ``--harp_keep`` are counted separately (unkeep). Implausible streamlines that are selected with ``--harp_keep``, but can not be cropped to end in the regions, are counted with the general pathway rules. With ``--report``, these numbers are also in the .html report.

.. note::

    Streamlines that are computed with ``--harp`` or the stop rules end only about 1 micrometer inside the regions, so their points must be saved precisely. By default, .trx files are written with float32 numbers, which are precise enough. With float16 numbers, points can move by more than 0.05 mm, and many ends can be out of their regions. Avoid filtering these files with ``--harp``.

.. note::

    The output of the filter command does not have the fields of the input tractogram, and the order of the streamlines can be different. To keep these, use the :doc:`harp` command to obtain the labels, followed by the :doc:`select` command. In this case, the ends of the streamlines are not cropped.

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
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet", "fatal", "error", "warn", "info", and "debug". Default=info.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500; border-bottom: 1px solid #000;">-f, --force</td>
           <td style="padding: 8px; border-bottom: 1px solid #000;">Force overwriting of existing file.</td>
       </tr>
   </table>
