fieldImport
===========

adds a new field to a tractogram (.trx or .vtk) or a surface mesh (.vtk) with values read from a file

The input can be a tractogram or a surface mesh, which is detected automatically. Owner, data type and dimension are ignored for Freesurfer .annot and .label files, which always have one integer for each vertex.

|

**Usage**

.. code-block:: bash

    ./trekker fieldImport [OPTIONS] <input> <input field data> <input field owner> <input field data type> <input field data dimension> <field name>

|

**Positionals**

- `<input> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk) or surface mesh (.vtk). The file is modified in place.

- `<input field data> TEXT:FILE REQUIRED`
  Input field data. For surface meshes, it can also be a Freesurfer .annot or .label file.

- `<input field owner> TEXT REQUIRED`
  Can be either "POINT" or "STREAMLINE" for tractograms, and either "VERTEX" or "FACE" for surface meshes

- `<input field data type> TEXT REQUIRED`
  Can be either "float" or "int"

- `<input field data dimension> INT REQUIRED`
  Dimension of the field data

- `<field name> TEXT REQUIRED`
  Field name to write in the output

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-L, --LUT TEXT:FILE</td>
           <td style="padding: 8px;">Look-up-table to convert the field values. Each row has an input and an output value. Only available for surface meshes.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500; border-bottom: 1px solid #000;">-A, --isASCII</td>
           <td style="padding: 8px; border-bottom: 1px solid #000;">Use this flag if the field data is in ASCII format, with values separated by white space.</td>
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
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet", "fatal", "error", "warn", "info", and "debug". Default=info.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500; border-bottom: 1px solid #000;">-f, --force</td>
           <td style="padding: 8px; border-bottom: 1px solid #000;">Force overwriting of existing field.</td>
       </tr>
   </table>
