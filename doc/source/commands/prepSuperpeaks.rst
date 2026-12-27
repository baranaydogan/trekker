prepSuperpeaks (experimental)
=============================

generates surface based priors for superficial fiber tracking

prepSuperpeaks output can be used for improved superficial fiber tracking using the :doc:`track` command.

Both hemispheres are processed when a Freesurfer folder is provided. Otherwise, a single white matter surface is processed, which requires the ``--inp_surface``, ``--inp_ref_image`` and ``--inp_labels`` options. At least one output must be specified.

In each hemisphere, deep white matter is a single piece without any holes. It is found in two steps:

1. A smooth map, which shows how deep each voxel is, is computed within white matter. It is zero on the cortex, and it increases with both the distance to the cortex and the thickness of white matter. Deep white matter is where this map is above a threshold, which is set with ``--maxSup``, and the distance to the cortex is larger than ``--minSup``. Thin gyri are therefore superficial. Small pieces that are separate, e.g., within thick gyri, are also labelled as superficial.
2. White matter is peeled from the cortex towards inside, until only deep white matter is left. Voxels that would split white matter or open a hole are not peeled. Therefore, large pieces that are separate are connected with a thin bridge, which passes through the deepest part between them.

``--maxSup`` is not a strict limit. For example, superficial white matter is thicker along a gyrus that is thin.

.. figure:: ../figures/superficial.svg
    :width: 100%
    :alt: White matter labels and superficial streamlines

    Left: the output of ``--out_labels`` with ``--extendToGM``, in a coronal slice of HCP subject 100307. Right: streamlines near the same slice, tracked using the superpeaks.

|

**Usage**

.. code-block:: bash

    ./trekker prepSuperpeaks [OPTIONS] [<Freesurfer_folder>]

|

**Positionals**

- `<Freesurfer_folder> TEXT:DIR`
  Path to Freesurfer folder of the subject

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--inp_surface TEXT:FILE</td>
           <td style="padding: 8px;">If Freesurfer directory can't be provided, define Freesurfer white matter surface, e.g., /surf/lh.white</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--inp_pial TEXT:FILE</td>
           <td style="padding: 8px;">If Freesurfer directory can't be provided, define Freesurfer pial surface for --extendToGM, e.g., /surf/lh.pial</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--inp_ref_image TEXT:FILE</td>
           <td style="padding: 8px;">If Freesurfer directory can't be provided, define Freesurfer reference image for space conversion, e.g., /mri/orig.mgz</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--inp_labels TEXT:FILE</td>
           <td style="padding: 8px;">If Freesurfer directory can't be provided, define Freesurfer surface labels, e.g., /label/lh.cortex.label</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_labels TEXT</td>
           <td style="padding: 8px;">Output white matter labels (.nii, .nii.gz)</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--out_dist TEXT</td>
           <td style="padding: 8px;">Output white matter distance (.nii, .nii.gz)</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_depth TEXT</td>
           <td style="padding: 8px;">Output white matter depth (.nii, .nii.gz)</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--out_superpeaks TEXT</td>
           <td style="padding: 8px;">Output superpeaks (.nii, .nii.gz)</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_superbias TEXT</td>
           <td style="padding: 8px;">Output superbias (.nii, .nii.gz). It goes from 1 at the cortex to 0 at deep white matter, and it is NaN outside superficial white matter. With --extendToGM, it is 1 in cortical gray matter.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--out_WM_surf TEXT</td>
           <td style="padding: 8px;">Output white matter surface with removed middle sagittal portion (.vtk)</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_deepWM_surf TEXT</td>
           <td style="padding: 8px;">Output deep white matter surface with removed middle sagittal portion (.vtk)</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--sulcalDepth FLOAT</td>
           <td style="padding: 8px;">Determines WM_SULCAL_FUNDUS. Default: 5 mm</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--wallDepth FLOAT</td>
           <td style="padding: 8px;">Determines WM_SULCAL_WALL and WM_GYRAL_CROWN. Default: 1 mm</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--minSup FLOAT</td>
           <td style="padding: 8px;">Superficial WM will be at least this thick. Default: 1 mm</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--maxSup FLOAT</td>
           <td style="padding: 8px;">Determines how thick superficial WM can be. White matter is superficial where it is thinner than a round bundle with this radius. Default: 5 mm</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--extendToGM</td>
           <td style="padding: 8px;">Continues superpeaks through cortical gray matter, along the straight lines between the matching points of Freesurfer's white matter and pial surfaces. There, superbias is 1 and the label is 7.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-t, --template TEXT:FILE</td>
           <td style="padding: 8px;">Input template image (.nii/.nii.gz). Default: Freesurfer reference image, or /mri/orig.mgz if Freesurfer directory is defined.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--voxDim FLOAT</td>
           <td style="padding: 8px;">Isotropic voxel dimension of the output images. Default: Voxel dimension of the template image.</td>
       </tr>
   </table>

|

**White matter labels**

Voxel values of the ``--out_labels`` image are: 1 = deep white matter, 2 = superficial white matter, 3 = sulcal fundus, 4 = sulcal wall, 5 = gyral crown, 6 = boundary, 7 = cortical gray matter (only with ``--extendToGM``).

|

**Superficial fiber tracking**

Superpeaks and superbias are used by the :doc:`track` command. For example:

.. code-block:: bash

    ./trekker prepSuperpeaks subject --out_superpeaks superpeaks.nii.gz --out_superbias superbias.nii.gz

    ./trekker track FOD.nii.gz -o tractogram.vtk --seed superbias.nii.gz --seed_count 10000 \
        --superpeaks superpeaks.nii.gz --superbias superbias.nii.gz \
        --minDataSupport 0.001 0.01 --minRadiusOfCurvature 0.1 0.5 \
        --stepSize 0.005 0.025 --writeStepSize 0.1 0.5 --probeLength 0.05 0.25

- **Superbias** shows where a voxel is between the cortex and deep white matter. It smoothly decreases from 1 at the white matter surface, i.e., at the cortex, to 0 at deep white matter. It is the solution of Laplace's equation, and superpeaks are its gradient. It does not depend on the thickness of superficial white matter. Values stay close to 1 within thin gyri, which do not reach deep white matter.
- Superbias is NaN outside superficial white matter (labels from 2 to 6), except in gray matter when ``--extendToGM`` is used. Where it is NaN, the `track` command does not use superpeaks, and tracking works as usual.
- **Tracking parameters** can have two values, which are used at the cortex and next to deep white matter. They change with the superbias between them. See :doc:`track` for details.

**Gray matter:** By default, superpeaks end at the white matter surface. With ``--extendToGM``, they continue until the pial surface. Each point of Freesurfer's white matter surface has a matching point on the pial surface, and superpeaks follow the straight lines between them. Parts without cortex, i.e., the medial wall, are not included. Since superbias is 1 in gray matter:

- Parameters that have two values use the value for the cortex in gray matter.
- Seeding from the superbias image, as in the example above, also places seeds in gray matter. To seed only from white matter, use another superbias image that is created without ``--extendToGM``.

In the `track` command, the strength of superpeaks depends on the minimum data support. Therefore, the values of ``--minDataSupport`` also change how much superpeaks are used compared to the FOD.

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
