harp
====

labels streamlines based on their end points and trajectories

HARP (Hierarchical Anatomical Refinement of Pathways) [Leserri2026]_ [Leserri2024]_ finds implausible streamlines, which are likely to be false positives, based on their end points and trajectories. The other streamlines are labelled based on the regions that they connect.

Streamlines are checked one level at a time, where each level uses finer regions. A streamline that is implausible at a level is not checked at the next one:

- **Level 0** finds the streamlines that are never in the brain, i.e., all of the streamline is in the background. This is checked together with level 1.

- **Level 1** finds the streamlines that enter cerebrospinal fluid (CSF), or have an end where streamlines can not end, e.g., in white matter.

- **Level 2** finds the streamlines with trajectories that do not fit the regions that they connect, e.g., when both ends are in the gray matter of the left hemisphere but the streamline enters the white matter of the right hemisphere.

- **Level 3** has a rule for the deep cerebellar nuclei (DCN). It is not used yet, because :doc:`prepHarp` does not prepare this region.

Rules are skipped if the segmentation does not have the regions that they need, e.g., only level 1 is checked with a level 1 segmentation. Streamlines are never implausible because of a missing region.

.. figure:: ../figures/harp_connections.svg
    :width: 100%
    :alt: Connections between HARP regions

    Six of the connections at level 2, from a whole-brain tractogram of HCP subject 100307.

|

**Usage**

.. code-block:: bash

    ./trekker harp [OPTIONS] <input_tractogram> <segmentation> <out_labels>

|

**Positionals**

- `<input_tractogram> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk, .tck, .trk)

- `<segmentation> TEXT:FILE REQUIRED`
  Anatomical segmentation created with :doc:`prepHarp`. It can be a surface (.vtk) or an image (.nii, .nii.gz), at any level. It must be in the same space as the tractogram.

- `<out_labels> TEXT REQUIRED`
  Output int64 type binary file that contains the label of each streamline. Labels have two numbers.

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_coarse_labels TEXT</td>
           <td style="padding: 8px;">Output int32 type binary file that contains the coarse label of each streamline.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--out_counts TEXT</td>
           <td style="padding: 8px;">Output CSV file with the number of streamlines for each label, level and rule. It has the columns label1, label2, name and count. Rows without a label are for the totals of levels and rules.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--useFastInsideTest</td>
           <td style="padding: 8px;">If used, a faster test finds whether points are inside the closed surfaces of the segmentation. By default, the winding number is computed for each point near the surface. Default: off.</td>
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
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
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

**Examples**

.. code-block:: bash

    # Prepare the segmentation
    ./trekker prepHarp freesurfer/subject harp_L2.vtk

    # Write the labels, the coarse labels, and the number of streamlines for each label
    ./trekker harp tractogram.trx harp_L2.vtk labels.bin --out_coarse_labels coarse_labels.bin --out_counts counts.csv

    # Select only the plausible streamlines
    ./trekker select tractogram.trx plausible.trx --label coarse_labels.bin,2

    # Select the streamlines that connect the left and right neocortical gray matter
    ./trekker select tractogram.trx commissural.trx --label labels.bin,201,202

.. note::

    Surfaces are more accurate than images. With images, the ends of streamlines are often in the voxels of a neighboring region, e.g., in white matter instead of gray matter, which makes them implausible (rule 3).

.. note::

    Streamlines that are computed with ``--harp`` or the stop rules end only about 1 micrometer inside the regions, so their points must be saved precisely. By default, .trx files are written with float32 numbers, which are precise enough. With float16 numbers, points can move by more than 0.05 mm, and many ends can be out of their regions. Then, plausible streamlines are labelled as implausible, usually because they break rule 3 (END).

.. note::

    If you intend to use HARP on whole-brain tractograms that were obtained with other tools, e.g., MRtrix ACT tractograms, please first use the :doc:`filter` command with the ``--harp`` option. This crops the ends of the streamlines so that HARP can classify the end points correctly. With ``--harp_keep all``, implausible streamlines are also kept, so that they can be labelled.

    .. code-block:: bash

        ./trekker filter MRtrix_ACT.tck --output tractogram.trx --harp harp_L2.vtk --harp_keep all
        ./trekker harp tractogram.trx harp_L2.vtk labels.bin

|

**Labels**

Each streamline has one label with two numbers, which are the numbers of the regions or rules in the tables below. The file has the two numbers of the first streamline, followed by those of the second, and so on.

- **Plausible streamlines** have the numbers of the regions at the two ends, where the smaller number is first. 99999 is used if an end is not in any of the regions, e.g., because a region is missing in the segmentation.

- **Implausible streamlines** have negative numbers: minus the numbers of the broken rules. The second number is 0 if there is only one. If there are more than two, the ones with the smallest numbers are used.

- The label is 0, 0 if the streamline was not checked, i.e., if it does not have any points.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Label</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Name</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Meaning</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">201, 202</td>
           <td style="padding: 8px;">LN_GM___RN_GM</td>
           <td style="padding: 8px;">Plausible, connects LN_GM and RN_GM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">4, 201</td>
           <td style="padding: 8px;">LN_GM___BS</td>
           <td style="padding: 8px;">Plausible, connects LN_GM and BS</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">201, 99999</td>
           <td style="padding: 8px;">LN_GM___UNKNOWN</td>
           <td style="padding: 8px;">Plausible, one end is in LN_GM and the other is not in any of the regions</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-4, 0</td>
           <td style="padding: 8px;">trj1</td>
           <td style="padding: 8px;">Implausible because of rule 4</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-2, -3</td>
           <td style="padding: 8px;">CSF+END</td>
           <td style="padding: 8px;">Implausible because of rules 2 and 3</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-4, -8</td>
           <td style="padding: 8px;">trj1+trj5</td>
           <td style="padding: 8px;">Implausible because of rules 4 and 8</td>
       </tr>
   </table>

**Coarse labels** only have the last level that was checked. It is negative if the streamline is implausible:

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Coarse label</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Meaning</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">2</td>
           <td style="padding: 8px;">Plausible</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-1</td>
           <td style="padding: 8px;">Implausible at level 1</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-2</td>
           <td style="padding: 8px;">Implausible at level 2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">1</td>
           <td style="padding: 8px;">Plausible, but level 2 was not checked, because the segmentation does not have the regions that it needs</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">0</td>
           <td style="padding: 8px;">Not checked</td>
       </tr>
   </table>

|

**Regions**

The finest regions of the segmentation are used, e.g., LN_GM is used instead of GM. See :doc:`prepHarp` for the regions of each level.

The numbers have two digits for each level after the first one, e.g., 201 and 202 are the parts of 2. So a region can have up to 99 parts.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Number</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Region</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Level</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Part of</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Can streamlines end here?</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">1</td>
           <td style="padding: 8px;">BG</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">-</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Background, i.e. outside of the brain</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">2</td>
           <td style="padding: 8px;">GM</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">-</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Gray matter</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">3</td>
           <td style="padding: 8px;">SUB</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">-</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Subcortical gray matter</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">4</td>
           <td style="padding: 8px;">BS</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">-</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Brain stem</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">5</td>
           <td style="padding: 8px;">WM</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">-</td>
           <td style="padding: 8px;">No</td>
           <td style="padding: 8px;">White matter</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">6</td>
           <td style="padding: 8px;">CSF</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">-</td>
           <td style="padding: 8px;">No</td>
           <td style="padding: 8px;">Cerebrospinal fluid</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">7</td>
           <td style="padding: 8px;">ABN</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">-</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Abnormality</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">8</td>
           <td style="padding: 8px;">OTH</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">-</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Other, e.g. vascular space and DBS electrodes. Only in the images of prepHarp, for vessels and hypointensities.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">201</td>
           <td style="padding: 8px;">LN_GM</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">GM</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Left neocortical gray matter</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">202</td>
           <td style="padding: 8px;">RN_GM</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">GM</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Right neocortical gray matter</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">203</td>
           <td style="padding: 8px;">CER_GM</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">GM</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Cerebellar gray matter</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">301</td>
           <td style="padding: 8px;">L_SUB</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">SUB</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Left subcortex</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">302</td>
           <td style="padding: 8px;">R_SUB</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">SUB</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Right subcortex</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">501</td>
           <td style="padding: 8px;">LN_WM</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">WM</td>
           <td style="padding: 8px;">No</td>
           <td style="padding: 8px;">Left neocortical white matter</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">502</td>
           <td style="padding: 8px;">RN_WM</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">WM</td>
           <td style="padding: 8px;">No</td>
           <td style="padding: 8px;">Right neocortical white matter</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">503</td>
           <td style="padding: 8px;">CER_WM</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">WM</td>
           <td style="padding: 8px;">No</td>
           <td style="padding: 8px;">Cerebellar white matter</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">50301</td>
           <td style="padding: 8px;">DCN_CER_WM</td>
           <td style="padding: 8px;">3</td>
           <td style="padding: 8px;">CER_WM</td>
           <td style="padding: 8px;">Yes</td>
           <td style="padding: 8px;">Deep cerebellar nuclei. prepHarp does not prepare this region.</td>
       </tr>
   </table>

|

**Rules**

Rule 1 is in level 0, but it is checked together with level 1. Streamlines that leave the brain, e.g., optic and cranial nerves, are plausible. They are terminated in the background (BG) during tracking.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Label</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Rule</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Level</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Implausible streamlines</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-1</td>
           <td style="padding: 8px;">MASK</td>
           <td style="padding: 8px;">0</td>
           <td style="padding: 8px;">Both ends are in BG, and never enters the brain</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-2</td>
           <td style="padding: 8px;">CSF</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">Enters cerebrospinal fluid</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-3</td>
           <td style="padding: 8px;">END</td>
           <td style="padding: 8px;">1</td>
           <td style="padding: 8px;">Has an end where streamlines can't end, e.g. in white matter</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-4, 0</td>
           <td style="padding: 8px;">trj1</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Both ends are in RN_GM, but enters LN_WM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-5</td>
           <td style="padding: 8px;">trj2</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Both ends are in LN_GM, but enters RN_WM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-6</td>
           <td style="padding: 8px;">trj3</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Connects LN_GM and BS, but enters RN_WM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-7</td>
           <td style="padding: 8px;">trj4</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Connects RN_GM and BS, but enters LN_WM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-8</td>
           <td style="padding: 8px;">trj5</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Both ends are in RN_GM, but enters BS</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-9</td>
           <td style="padding: 8px;">trj6</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Both ends are in LN_GM, but enters BS</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-10</td>
           <td style="padding: 8px;">trj7</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Connects LN_GM and RN_GM, but enters BS</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-11</td>
           <td style="padding: 8px;">trj8</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Both ends are in BS, but enters LN_WM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-12</td>
           <td style="padding: 8px;">trj9</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Both ends are in BS, but enters RN_WM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-13</td>
           <td style="padding: 8px;">trj10</td>
           <td style="padding: 8px;">2</td>
           <td style="padding: 8px;">Both ends are in BS, but enters CER_WM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-14</td>
           <td style="padding: 8px;">trj11</td>
           <td style="padding: 8px;">3</td>
           <td style="padding: 8px;">Ends in LN_GM or RN_GM and enters DCN_CER_WM, but does not enter SUB</td>
       </tr>
   </table>

|

**References**

.. [Leserri2026] Leserri S, Rockland K.S., Aydogan D.B., "HARP: Hierarchical anatomical refinement of pathways for whole-brain tractography" (under review) 2026
.. [Leserri2024] `Leserri S, Aydogan D.B., "HARP: Hierarchical anatomical refinement of pathways in tractography", Proceedings of the 32nd Annual Meeting of the International Society of Magnetic Resonance in Medicine (ISMRM) 2024 <https://doi.org/10.58530/2024/2160>`__
