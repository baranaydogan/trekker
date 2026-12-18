surface
=======

surface mesh commands

Surface meshes can be read in .vtk, .gii, and Freesurfer (.orig, .pial, .white, .inflated, .sphere, .smoothwm) formats, and written in .vtk and .gii formats. Use :doc:`info` to display information about a surface mesh.

|

**Usage**

.. code-block:: bash

    ./trekker surface SUBCOMMAND [OPTIONS]

|

.. contents:: **Subcommands**
   :local:
   :depth: 1

|

convert
-------

converts surface mesh file formats and coordinates

Only the mesh is converted. Fields of the input surface are not written to the output.

**Usage**

.. code-block:: bash

    ./trekker surface convert [OPTIONS] <input_surface> <output_surface>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-m, --mode TEXT</td>
           <td style="padding: 8px;">Mode can be "FSLtoRASmm", "Freesurfer2RASmm" or "format". Default is "format", which only converts the file format.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-r, --reference TEXT:FILE</td>
           <td style="padding: 8px;">Reference image, which is required for the "FSLtoRASmm" and "Freesurfer2RASmm" modes. For "Freesurfer2RASmm", use the orig.mgz image under the Freesurfer /mri directory.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

splitConnectedComponents
------------------------

splits a surface mesh into its connected components

**Usage**

.. code-block:: bash

    ./trekker surface splitConnectedComponents [OPTIONS] <input_surface> <output_prefix>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_prefix> TEXT REQUIRED`
  Output prefix. Files are named as ``<output_prefix>_1.vtk``, ``<output_prefix>_2.vtk``, etc. If the input is a .gii file, then the outputs are also .gii files.

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

fieldRemove
-----------

removes a field from a surface mesh (.vtk only)

**Usage**

.. code-block:: bash

    ./trekker surface fieldRemove [OPTIONS] <input_surface> <field_name>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk). The file is modified in place.

- `<field_name> TEXT REQUIRED`
  Name of the field to remove

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
   </table>

|

fieldExport
-----------

exports fields from a surface mesh (.vtk only)

**Usage**

.. code-block:: bash

    ./trekker surface fieldExport [OPTIONS] <input_surface> <output_file>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk)

- `<output_file> TEXT REQUIRED`
  Output text file. Each row has the values of a vertex or a face, separated with spaces.

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--fields TEXT ... REQUIRED</td>
           <td style="padding: 8px;">Names of the fields to export, separated with commas, e.g., field1,field2,field4</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-s, --skipFieldNames</td>
           <td style="padding: 8px;">Skip writing of field names in the first row of the output</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

fieldImport
-----------

adds a new field to a surface mesh with values read from a file (.vtk only)

Owner, data type and dimension are ignored for Freesurfer .annot and .label files, which always have one integer for each vertex.

**Usage**

.. code-block:: bash

    ./trekker surface fieldImport [OPTIONS] <input_surface> <input_field_data> <input_field_owner> <input_field_data_type> <input_field_data_dimension> <field_name>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk). The file is modified in place.

- `<input_field_data> TEXT:FILE REQUIRED`
  Input field data. Can be a Freesurfer .annot or .label file, or a file with the values of the field.

- `<input_field_owner> TEXT REQUIRED`
  Can be either "VERTEX" or "FACE"

- `<input_field_data_type> TEXT REQUIRED`
  Can be either "float" or "int"

- `<input_field_data_dimension> INT REQUIRED`
  Dimension of the field data

- `<field_name> TEXT REQUIRED`
  Field name to write in the surface

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-L, --LUT TEXT:FILE</td>
           <td style="padding: 8px;">Look-up-table to convert the field values. Each row has an input and an output value.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-A, --isASCII</td>
           <td style="padding: 8px;">Use this flag if the field data is in ASCII format</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing field</td>
       </tr>
   </table>

|

extractFSannotTable
-------------------

extracts the color table and anatomical labels from a Freesurfer .annot file

**Usage**

.. code-block:: bash

    ./trekker surface extractFSannotTable [OPTIONS] <input_annot> <output_file>

**Positionals**

- `<input_annot> TEXT:FILE REQUIRED`
  Input .annot file

- `<output_file> TEXT REQUIRED`
  Output text file. Each row has the code, name, and the red, green and blue values of a label, separated with spaces.

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

shiftVerticesBetweenSurfaces
----------------------------

shifts vertices of the first surface towards the second surface

**Usage**

.. code-block:: bash

    ./trekker surface shiftVerticesBetweenSurfaces [OPTIONS] <input_surface_1> <input_surface_2> <output_surface>

**Positionals**

- `<input_surface_1> TEXT:FILE REQUIRED`
  First surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<input_surface_2> TEXT:FILE REQUIRED`
  Second surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-s, --shift FLOAT REQUIRED</td>
           <td style="padding: 8px;">Shift amount. 0 gives the first surface, 1 gives the second surface, and values in between give surfaces that are proportionally between them. Shift can also be negative or larger than 1.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

removeVertices
--------------

removes vertices from a surface mesh

Either the ``--mask`` or the ``--field`` option is required. If neither ``--label`` nor ``--range`` is used, then all the vertices with non-zero values are removed. Faces are kept only if all their vertices are kept. If the field belongs to faces, then the selection is averaged on the vertices.

**Usage**

.. code-block:: bash

    ./trekker surface removeVertices [OPTIONS] <input_surface> <output_surface>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--mask TEXT:FILE</td>
           <td style="padding: 8px;">Mask file. Can be a Freesurfer .annot file, or a binary file with one 32-bit integer for each vertex.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--field TEXT</td>
           <td style="padding: 8px;">Name of the field to use as mask (.vtk only)</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-l, --label INT</td>
           <td style="padding: 8px;">Label to remove from the mask or the field</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-r, --range [FLOAT,FLOAT]</td>
           <td style="padding: 8px;">Value range to remove from the mask or the field, e.g., --range 0.5 1</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

selectVertices
--------------

selects vertices from a surface mesh

Either the ``--mask`` or the ``--field`` option is required. If none of the ``--label``, ``--range`` and ``--IDs`` options are used, then all the vertices with non-zero values are selected. Faces are kept only if all their vertices are kept. If the field belongs to faces, then the selection is averaged on the vertices.

**Usage**

.. code-block:: bash

    ./trekker surface selectVertices [OPTIONS] <input_surface> <output_surface>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--mask TEXT:FILE</td>
           <td style="padding: 8px;">Mask file. Can be a Freesurfer .annot file, or a binary file with one 32-bit integer for each vertex.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--field TEXT</td>
           <td style="padding: 8px;">Name of the field to use as mask (.vtk only)</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-l, --label INT</td>
           <td style="padding: 8px;">Label to select from the mask or the field</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-r, --range [FLOAT,FLOAT]</td>
           <td style="padding: 8px;">Value range to select from the mask or the field, e.g., --range 0.5 1</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--IDs INT ...</td>
           <td style="padding: 8px;">Labels to select from the mask or the field, separated with commas, e.g., 1,2,3</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

replaceVertices
---------------

replaces vertices of the first surface mesh with those of the second one

Faces and fields of the first surface mesh are kept.

**Usage**

.. code-block:: bash

    ./trekker surface replaceVertices [OPTIONS] <input_surface_1> <input_surface_2>

**Positionals**

- `<input_surface_1> TEXT:FILE REQUIRED`
  First surface mesh (.vtk). The file is modified in place, which requires the ``--force`` option.

- `<input_surface_2> TEXT:FILE REQUIRED`
  Second surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of the first surface mesh</td>
       </tr>
   </table>

|

remesh
------

remeshes a surface mesh

Only one of the ``--vertexCount``, ``--faceArea``, ``-x`` and ``--template`` options can be used. If none of them are used, then the vertex count of the input mesh is used.

**Usage**

.. code-block:: bash

    ./trekker surface remesh [OPTIONS] <input_surface> <output_surface>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--vertexCount INT</td>
           <td style="padding: 8px;">Vertex count in the remeshed surface</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--faceArea FLOAT</td>
           <td style="padding: 8px;">Average face area of the remeshed surface</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-x FLOAT</td>
           <td style="padding: 8px;">Vertex count in the remeshed surface will be x times the vertex count in the input mesh</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-t, --template TEXT:FILE</td>
           <td style="padding: 8px;">Template surface to approximately match the average area of a face</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-s, --smooth INT</td>
           <td style="padding: 8px;">Number of Laplacian smoothing iterations for face normals. This does not smooth the mesh itself, but it is needed particularly for anisotropic remeshing. Default=1.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-a, --anisotropy FLOAT</td>
           <td style="padding: 8px;">Anisotropy factor. Default=0.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

repair
------

repairs a surface mesh

**Usage**

.. code-block:: bash

    ./trekker surface repair [OPTIONS] <input_surface> <output_surface>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--removeSmallConnectedComponents FLOAT</td>
           <td style="padding: 8px;">Removes connected components whose areas are smaller than the given value. If no value is given, all components except the largest are removed.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--fillHoles FLOAT</td>
           <td style="padding: 8px;">Fills all holes whose areas are smaller than the given value. If no value is given, all holes except the largest are filled.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--removeSmallFaces FLOAT</td>
           <td style="padding: 8px;">Removes faces whose areas are smaller than this value. Default=0.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-w, --watertight</td>
           <td style="padding: 8px;">Iteratively fills the mesh to enforce a watertight surface</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-o, --singleOpen</td>
           <td style="padding: 8px;">Keeps the largest component with a single hole</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-c, --singleClosed</td>
           <td style="padding: 8px;">Keeps the largest component and closes all the holes</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

smooth
------

smooths a surface mesh

**Usage**

.. code-block:: bash

    ./trekker surface smooth [OPTIONS] <input_surface> <output_surface>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-i, --iterations INT:NONNEGATIVE</td>
           <td style="padding: 8px;">Number of Laplacian smoothing iterations. Default=1.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

merge
-----

merges two surface meshes

**Usage**

.. code-block:: bash

    ./trekker surface merge [OPTIONS] <input_surface_1> <input_surface_2> <output_surface>

**Positionals**

- `<input_surface_1> TEXT:FILE REQUIRED`
  First surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<input_surface_2> TEXT:FILE REQUIRED`
  Second surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-g, --glue</td>
           <td style="padding: 8px;">Glues the boundaries of two open surfaces</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

diff
----

removes the second surface mesh from the first one

Vertices of the first surface mesh that overlap with those of the second one are removed.

**Usage**

.. code-block:: bash

    ./trekker surface diff [OPTIONS] <input_surface_1> <input_surface_2> <output_surface>

**Positionals**

- `<input_surface_1> TEXT:FILE REQUIRED`
  First surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<input_surface_2> TEXT:FILE REQUIRED`
  Second surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

flipNorm
--------

flips the directions of the normal vectors of a surface mesh

**Usage**

.. code-block:: bash

    ./trekker surface flipNorm [OPTIONS] <input_surface> [<output_surface>]

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT`
  Output surface mesh (.vtk, .gii). If it is not given, the input is overwritten, which requires the ``--force`` option.

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

inflate
-------

moves vertices in the direction of the surface normals

**Usage**

.. code-block:: bash

    ./trekker surface inflate [OPTIONS] <input_surface> <output_surface>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-i, --inflate FLOAT REQUIRED</td>
           <td style="padding: 8px;">Amount to move the vertices in the direction of the surface normals. Negative values deflate the surface.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

splitWithPlane
--------------

splits a surface mesh into two with a plane

**Usage**

.. code-block:: bash

    ./trekker surface splitWithPlane [OPTIONS] <input_surface> <output_surface_1> <output_surface_2>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface_1> TEXT REQUIRED`
  Output surface mesh that is in front of the plane (.vtk, .gii)

- `<output_surface_2> TEXT REQUIRED`
  Output surface mesh that is behind the plane (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--point FLOAT x 3 REQUIRED</td>
           <td style="padding: 8px;">A point on the plane, e.g., --point 10 -5 20</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--normal FLOAT x 3 REQUIRED</td>
           <td style="padding: 8px;">Plane normal, e.g., --normal 0 0 1</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

map2image
---------

maps a surface mesh on an image

**Usage**

.. code-block:: bash

    ./trekker surface map2image [OPTIONS] <input_surface> <output_image>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_image> TEXT REQUIRED`
  Output image (.nii, .nii.gz)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-t, --template TEXT:FILE</td>
           <td style="padding: 8px;">Template image (.nii, .nii.gz), which must have isotropic voxels</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-m, --mode TEXT</td>
           <td style="padding: 8px;">Options are: "mask", "boundary", "mask+boundary", "pvf" (partial volume fractions), "edt" (Euclidean distance transform), "mat" (medial axis transform), "mis" (the radius of maximal inscribed sphere). Default="mask+boundary".</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--fieldName TEXT</td>
           <td style="padding: 8px;">Name of the field to write on the image (.vtk only). Field must be 1 dimensional and have integer values.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--voxDim FLOAT</td>
           <td style="padding: 8px;">Isotropic voxel dimension of the output image, if a template is not used. Default=1.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--is2D</td>
           <td style="padding: 8px;">Ignore the 3D region covered by the surface and use only the mesh</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

|

calcFiberFlux
-------------

computes fiber flux through a surface mesh (.vtk only)

**Usage**

.. code-block:: bash

    ./trekker surface calcFiberFlux [OPTIONS] <input_surface> <input_FOD> <field_name>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk). The file is modified in place.

- `<input_FOD> TEXT:FILE REQUIRED`
  Input FOD image (.nii, .nii.gz)

- `<field_name> TEXT REQUIRED`
  Name to use for the flux fields, which are written as ``face_<field_name>`` and ``vertex_<field_name>``

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--inflate FLOAT</td>
           <td style="padding: 8px;">Computes the flux after moving the vertices in the direction of the surface normals by the given amount. The mesh itself is not modified. Default=0.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing fields</td>
       </tr>
   </table>

|

curvature
---------

computes Gaussian and mean curvatures of a surface mesh (.vtk only)

**Usage**

.. code-block:: bash

    ./trekker surface curvature [OPTIONS] <input_surface> <field_name>

**Positionals**

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk). The file is modified in place.

- `<field_name> TEXT REQUIRED`
  Name to use for the curvature fields. Gaussian and mean curvatures are written as ``<field_name>_K`` and ``<field_name>_H.``

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing fields</td>
       </tr>
   </table>
