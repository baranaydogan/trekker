prepHarp (experimental)
=======================

prepares the anatomical segmentation for HARP

Creates a segmentation from a Freesurfer folder, which has the regions of HARP (Hierarchical Anatomical Refinement of Pathways). See :doc:`harp` for the levels and rules of HARP.

The output is either a surface or an image:

- **surface**: One .vtk file with the closed surfaces of all regions. The vertex field ``harp`` has the number of the region.

- **image**: Integer image, where each voxel has the number of its region. It is made from the voxels of ``mri/aparc+aseg.mgz`` and has the same grid. This is much faster but less accurate, because regions can not be finer than the voxels.

.. note::

    The outputs are for the :doc:`harp` command, and for the ``--harp`` option of :doc:`track` and :doc:`filter`.

|

**Usage**

.. code-block:: bash

    ./trekker prepHarp [OPTIONS] <Freesurfer_folder> <output>

    # Level 2 surface
    ./trekker prepHarp freesurfer/subject harp_L2.vtk

    # Level 1 image
    ./trekker prepHarp freesurfer/subject harp_L1.nii.gz --level 1 --type image

|

**Positionals**

- `<Freesurfer_folder> TEXT:DIR REQUIRED`
  Path to Freesurfer folder

- `<output> FILE REQUIRED`
  Output segmentation. This must be a .vtk file for surfaces, and a .nii or .nii.gz file for images.

|

**Regions**

.. figure:: ../figures/harp_regions.svg
    :width: 100%
    :alt: Regions of HARP

    Regions of levels 1 and 2, with their numbers.

.. figure:: ../figures/harp_slices.svg
    :width: 100%
    :alt: HARP segmentation

    Level 2 segmentation of HCP subject 100307, as an image.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Number</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Region</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Level</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">1</td>
           <td style="padding: 8px;">BG</td>
           <td style="padding: 8px;">background, i.e., outside of the brain</td>
           <td style="padding: 8px;">1, 2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">2</td>
           <td style="padding: 8px;">GM</td>
           <td style="padding: 8px;">gray matter</td>
           <td style="padding: 8px;">1</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">201</td>
           <td style="padding: 8px;">LN_GM</td>
           <td style="padding: 8px;">left neocortical gray matter</td>
           <td style="padding: 8px;">2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">202</td>
           <td style="padding: 8px;">RN_GM</td>
           <td style="padding: 8px;">right neocortical gray matter</td>
           <td style="padding: 8px;">2</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">203</td>
           <td style="padding: 8px;">CER_GM</td>
           <td style="padding: 8px;">cerebellar gray matter</td>
           <td style="padding: 8px;">2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">3</td>
           <td style="padding: 8px;">SUB</td>
           <td style="padding: 8px;">subcortical gray matter</td>
           <td style="padding: 8px;">1</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">301</td>
           <td style="padding: 8px;">L_SUB</td>
           <td style="padding: 8px;">left subcortex</td>
           <td style="padding: 8px;">2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">302</td>
           <td style="padding: 8px;">R_SUB</td>
           <td style="padding: 8px;">right subcortex</td>
           <td style="padding: 8px;">2</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">4</td>
           <td style="padding: 8px;">BS</td>
           <td style="padding: 8px;">brain stem</td>
           <td style="padding: 8px;">1, 2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">5</td>
           <td style="padding: 8px;">WM</td>
           <td style="padding: 8px;">white matter</td>
           <td style="padding: 8px;">1</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">501</td>
           <td style="padding: 8px;">LN_WM</td>
           <td style="padding: 8px;">left neocortical white matter</td>
           <td style="padding: 8px;">2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">502</td>
           <td style="padding: 8px;">RN_WM</td>
           <td style="padding: 8px;">right neocortical white matter</td>
           <td style="padding: 8px;">2</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">503</td>
           <td style="padding: 8px;">CER_WM</td>
           <td style="padding: 8px;">cerebellar white matter</td>
           <td style="padding: 8px;">2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">6</td>
           <td style="padding: 8px;">CSF</td>
           <td style="padding: 8px;">cerebrospinal fluid</td>
           <td style="padding: 8px;">1, 2</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">7</td>
           <td style="padding: 8px;">ABN</td>
           <td style="padding: 8px;">abnormality, only with <code>--abnormality</code></td>
           <td style="padding: 8px;">1, 2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">8</td>
           <td style="padding: 8px;">OTH</td>
           <td style="padding: 8px;">other, only in images: vessels, and hypointensities outside of white matter</td>
           <td style="padding: 8px;">1, 2</td>
       </tr>
   </table>

In images:

- White matter that has no side in Freesurfer, e.g., the corpus callosum, gets the side of the nearest white matter.
- Everything outside of the Freesurfer segmentation is BG. This includes the space in the sulci, and the optic chiasm.
- The brain stem is not enlarged.
- Voxels that are not in any region are 0.

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--level INT</td>
           <td style="padding: 8px;">HARP level of the regions. It can be 1 (tissue types) or 2 (parts of the tissues, e.g., left and right). Default: 2</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--type TEXT</td>
           <td style="padding: 8px;">Type of the output. It can be "surface" or "image". Default: surface</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--abnormality TEXT</td>
           <td style="padding: 8px;">Path to abnormality mask/surface to include in the output (.nii, .nii.gz, .vtk, .gii). In images, it does not replace gray matter, subcortex and brain stem.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--fslFirst TEXT</td>
           <td style="padding: 8px;">Use FSL First results for subcortical and brainstem surfaces. Only for surfaces.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--cereDistThresh FLOAT</td>
           <td style="padding: 8px;">Distance threshold from the brain stem to separate cerebellar white matter. Only for surfaces. Default: 0.5 mm</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--enlargeBrainStem FLOAT</td>
           <td style="padding: 8px;">Enlarge or shrink brain stem. Only for surfaces. Default: 5 mm</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--faceArea FLOAT</td>
           <td style="padding: 8px;">Average area of output triangles. Only for surfaces. Default: 0.25 mm^2</td>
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
           <td style="padding: 8px; font-weight: 500; border-bottom: 1px solid #000;">-f, --force</td>
           <td style="padding: 8px; border-bottom: 1px solid #000;">Force overwriting of existing file.</td>
       </tr>
   </table>
