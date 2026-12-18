fieldExport
===========

exports fields from a tractogram (.trx or .vtk) or a surface mesh (.vtk) to a .csv file

The input can be a tractogram or a surface mesh, which is detected automatically.

|

**Usage**

.. code-block:: bash

    ./trekker fieldExport [OPTIONS] <input> <output file>

|

**Positionals**

- `<input> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk) or surface mesh (.vtk)

- `<output file> TEXT REQUIRED`
  Output file name (.csv). Each row has the values of a point, streamline, vertex or face, separated with spaces.

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-s, --skipFieldNames</td>
           <td style="padding: 8px;">Skip writing of field names in the first row of output.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--fields TEXT ... REQUIRED</td>
           <td style="padding: 8px;">Names of the fields to export that are separated with comma, e.g., field1,field2,field4.</td>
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
           <td style="padding: 8px; border-bottom: 1px solid #000;">Force overwriting of existing file.</td>
       </tr>
   </table>
