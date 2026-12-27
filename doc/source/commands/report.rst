report
======

writes a report for quality control (.html)

The report is one .html file that opens in a web browser. It does not need anything else, e.g., an internet connection.

The report always has the number and lengths of the streamlines, their density along three directions, and a 3D view. The other parts are shown when their inputs are given:

- **\-\-harp**: :doc:`HARP <harp>` categories, i.e., plausible connections between regions, and the rules broken by implausible streamlines. If this is a surface, streamline density and crossing angles are also shown on the cortex and subcortex.

- **\-\-cortex**: uses this surface for the cortex, e.g., when there is no HARP surface. This must be the surface between white and gray matter, e.g., from the `--out_WM_surf` option of :doc:`prepSuperpeaks`.

- **\-\-json**: options and results of tracking, and why streamlines were discarded.

The :doc:`track` and :doc:`filter` commands can write the same report at the end, with their ``--report`` option.

|

**Usage**

.. code-block:: bash

    ./trekker report [OPTIONS] <input_tractogram> <output_report>

|

**Positionals**

- `<input_tractogram> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk, .tck, .trk)

- `<output_report> TEXT REQUIRED`
  Output report (.html)

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--harp TEXT:FILE</td>
           <td style="padding: 8px;">Anatomical segmentation created with prepHarp (.vtk, .nii, .nii.gz).</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--cortex TEXT:FILE</td>
           <td style="padding: 8px;">Surface between cortical white and gray matter (.vtk, .gii). By default, this is taken from the --harp surface.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--subcortex TEXT:FILE</td>
           <td style="padding: 8px;">Surface of the subcortex (.vtk, .gii). By default, the subcortex in the --harp surface is used.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--outline TEXT:FILE</td>
           <td style="padding: 8px;">Surface to draw around the streamlines in the 3D view (.vtk, .gii). By default, the white matter and brain stem in the --harp surface are used, or the --cortex surface.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--json TEXT:FILE</td>
           <td style="padding: 8px;">Tracking details written by the track command (.json). By default, the .json file next to the tractogram is used if there is one with the same name.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--voxDim FLOAT:POSITIVE</td>
           <td style="padding: 8px;">Voxel dimension of the density images. Default: 2 mm</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_metrics TEXT</td>
           <td style="padding: 8px;">Output file that only has the measurements (.json).</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--useFastInsideTest</td>
           <td style="padding: 8px;">If used, a faster test finds whether points are inside the closed surfaces of the HARP segmentation. By default, the winding number is computed for each point near the surface. Default: off.</td>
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

**Measurements**

All measurements use the original files, and they are not changed in any way. For example, values on surfaces are the same as those of the :doc:`track2surf` command. Streamlines and surfaces are simplified only for showing them:

- The 3D view has a random sample of the streamlines, which is always the same for the same tractogram. Each HARP category has its own sample, so the small ones can be seen too.

- Each triangle that is shown has the mean of the original ones that it covers. Tables have the values from the original surfaces.

The cortex in a HARP surface is the part of the left and right neocortical white matter surfaces (LN_WM and RN_WM) that is next to the gray matter. The medial wall is not included. This requires a segmentation at level 2 or higher.

Crossing angle is 90 degrees when a streamline goes straight through the surface. A streamline counts once for each triangle that it crosses, whether it ends there or passes through. Parts of the surfaces are on the left if the mean of their x coordinates is negative.

The fraction of the surface area that has streamlines depends on the sizes of the triangles and the number of streamlines, so it can be compared only if these are similar.

The measurements can also be written to a file with `--out_metrics`. The file also has the version of Trekker that wrote the report. Use the same version for the reports that will be compared.

Reports have the names of the files, but not their folders.

|

**Example**

.. code-block:: bash

    ./trekker report tracks.vtk report.html --harp harpL2.vtk

    # Write the report together with the tractogram
    ./trekker filter tracks.vtk --output plausible.vtk --harp harpL2.vtk --report

|

**Notes**

- If the tractogram was not filtered with HARP, many streamlines can have an end that is not in any region, because :doc:`filter` crops the ends at the regions. HARP counts are then only approximate, and the report shows a note about this.

- The report needs a browser that supports WebGL 2 for the 3D views, e.g., Chrome 80, Firefox 113 or Safari 16.4, or a newer version.
