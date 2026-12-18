fieldRemove
===========

removes a field from a tractogram (.trx or .vtk) or a surface mesh (.vtk)

The input can be a tractogram or a surface mesh, which is detected automatically.

|

**Usage**

.. code-block:: bash

    ./trekker fieldRemove [OPTIONS] <input> <field name>

|

**Positionals**

- `<input> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk) or surface mesh (.vtk). The file is modified in place.

- `<field name> TEXT REQUIRED`
  Field name to remove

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
   </table>
