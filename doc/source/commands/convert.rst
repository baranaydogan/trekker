convert
=======

converts tractogram, surface mesh and image file formats

The input can be a tractogram, a surface mesh or an image, which is detected automatically. Only the mesh is converted for surfaces. Fields of the input surface are not written to the output. The datatype and the values do not change for images. The exceptions are integer images with a scaling factor, which are written as FLOAT32. Options are not used for images.

|

**Usage**

.. code-block:: bash

    ./trekker convert [OPTIONS] <input> <output>

|

**Positionals**

- `<input> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk, .tck, .trk), surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm), or image (.nii, .nii.gz, .mgh, .mgz)

- `<output> TEXT REQUIRED`
  Output tractogram (.trx, .vtk, .tck, .trk), surface mesh (.vtk, .gii), or image (.nii, .nii.gz, .mgh, .mgz)

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-r, --reference TEXT:FILE</td>
           <td style="padding: 8px;">Image to use as reference space (needed for converting .vtk/.tck to .trk, and vice versa). Optional for .trx output. For surface meshes, it is required for the "FSLtoRASmm" and "Freesurfer2RASmm" modes. For "Freesurfer2RASmm", use the orig.mgz image under the Freesurfer /mri directory.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-m, --mode TEXT</td>
           <td style="padding: 8px;">Conversion mode for surface meshes. Can be "FSLtoRASmm", "Freesurfer2RASmm" or "format". Default is "format", which only converts the file format.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-a, --ascii</td>
           <td style="padding: 8px;">Write ASCII output. Only available for tractograms, when the output is .vtk.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-d, --dtype TEXT</td>
           <td style="padding: 8px;">Coordinate dtype for .trx output (float16, float32). Default=float32. Files are smaller with float16, but points can move by more than 0.05 mm, which can change the regions where streamlines end.</td>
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
