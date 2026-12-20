info
========

displays information about input file

|

**Usage**

.. code-block:: bash

    ./trekker info [OPTIONS] <input>

|

**Positionals**

- `<input> TEXT:FILE REQUIRED`
  Input file. Can be a tractogram (.trx, .vtk, .tck, .trk), a surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm), or an image (.nii, .nii.gz, .mgh, .mgz).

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
       <tr>
           <td style="padding: 8px; font-weight: 500; border-bottom: 1px solid #000;">-v, --verbose TEXT</td>
           <td style="padding: 8px; border-bottom: 1px solid #000;">Verbose level. Options are "quiet", "fatal", "error", "warn", "info", and "debug". Default=info.</td>
       </tr>
   </table>
