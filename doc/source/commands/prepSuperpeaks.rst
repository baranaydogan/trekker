prepSuperpeaks (experimental)
=============================

generates surface based priors for superficial fiber tracking

prepSuperpeaks output can be used for improved superficial fiber tracking using the :doc:`track` command.

Both hemispheres are processed when a Freesurfer folder is provided. Otherwise, a single white matter surface is processed, which requires the ``--inp_surface``, ``--inp_ref_image`` and ``--inp_labels`` options. At least one output must be specified.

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
           <td style="padding: 8px; font-weight: 500;">--inp_ref_image TEXT:FILE</td>
           <td style="padding: 8px;">If Freesurfer directory can't be provided, define Freesurfer reference image for space conversion, e.g., /mri/orig.mgz</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--inp_labels TEXT:FILE</td>
           <td style="padding: 8px;">If Freesurfer directory can't be provided, define Freesurfer surface labels, e.g., /label/lh.cortex.label</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--out_labels TEXT</td>
           <td style="padding: 8px;">Output white matter labels (.nii, .nii.gz)</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_dist TEXT</td>
           <td style="padding: 8px;">Output white matter distance (.nii, .nii.gz)</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--out_depth TEXT</td>
           <td style="padding: 8px;">Output white matter depth (.nii, .nii.gz)</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_superpeaks TEXT</td>
           <td style="padding: 8px;">Output superpeaks (.nii, .nii.gz)</td>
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
           <td style="padding: 8px;">Superficial WM will be at most this thick. Default: 5 mm</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-t, --template TEXT:FILE</td>
           <td style="padding: 8px;">Input template image (.nii/.nii.gz). Default: Freesurfer reference image, or /mri/orig.mgz if Freesurfer directory is defined.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--voxDim FLOAT</td>
           <td style="padding: 8px;">Isotropic voxel dimension of the output images. Default: Voxel dimension of the template image.</td>
       </tr>
   </table>

|

**White matter labels**

Voxel values of the ``--out_labels`` image are: 1 = deep white matter, 2 = superficial white matter, 3 = sulcal fundus, 4 = sulcal wall, 5 = gyral crown, 6 = boundary.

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
