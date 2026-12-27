Anatomical constraints
======================

.. Note::

    - Whole-brain tractography with anatomical constraints is currently an experimental feature in Trekker.

    - Please submit an issue in our `GitHub repository <https://github.com/dmritrekker/trekker/issues>`__ or send an e-mail to `baran.aydogan@uef.fi <mailto:baran.aydogan@uef.fi>`__ if you encounter any problems or have suggestions.

Trekker can use an anatomical segmentation to decide where streamlines start, stop and end. This builds on the anatomically-constrained tractography (ACT) framework [Smith2012]_ [Yeh2017]_, and has additional options, e.g., for intracortical and cranial tractography.

First, create an anatomical segmentation from a Freesurfer folder with the `prepHarp <../commands/prepHarp.html>`__ command. The segmentation can then be used for fiber tracking with the ``--harp`` option of the `track <../commands/track.html>`__ command, or for cropping existing streamlines with the ``--harp`` option of the `filter <../commands/filter.html>`__ command:

.. code-block:: bash

    ./trekker prepHarp freesurfer/subject harp_L2.vtk
    ./trekker track FOD.nii.gz --output tractogram.trx --seed_count 10000 --harp harp_L2.vtk

The segmentation can be a surface or an image, at any level. The rules below use the tissue types, which include all of their parts, e.g., GM is LN_GM, RN_GM and CER_GM in a level 2 segmentation. See `prepHarp <../commands/prepHarp.html>`__ for the list of regions.

After these rules, the ``--harp`` option also discards the implausible streamlines. To use only the anatomical constraints, add ``--harp_keep all``. See the `harp <../commands/harp.html>`__ command for details.

.. Important::

    **Known issue:** The surfaces created by ``prepHarp`` are known to intersect each other. This may cause problems for some applications.
    
    While we are still working on improvements for future releases, we advise to check the surfaces carefully before use to ensure they are adequate for the application in question. 
    
    An example showing the intersecting surfaces is shown below:

    .. figure:: surface_overlap.png
        :scale: 25 %
        :alt: Surfaces showing overlaps


**Common rules**

When the ``--harp`` option is used, the following rules are **always** applied:

- **Seeding**: Seeds are randomly generated in white matter (WM) and brain stem (BS).
- **Allowed endpoints**: Streamlines are required to end inside gray matter (GM), subcortical structures (SUB), brain stem (BS), abnormality (ABN), background (BG), or other (OTH).
- **Exclusion**: Streamlines are discarded if they enter cerebrospinal fluid (CSF).

|

**Default behavior**

In addition to the common rules, Trekker applies specific rules for different regions by default. These rules control seeding within these regions and how streamlines behave upon entering or exiting them.

.. figure:: ../figures/constraints.svg
    :width: 100%
    :alt: Anatomical constraints

    Where streamlines end by default, and with the options that change this. GM: gray matter, WM: white matter, SUB: subcortex, BS: brain stem, CSF: cerebrospinal fluid, BG: background.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Region</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Seeding</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Stop after entry</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Stop before exit</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">Gray matter (GM)</td>
           <td style="padding: 8px;">OFF</td>
           <td style="padding: 8px;">ON</td>
           <td style="padding: 8px;">OFF</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">Background (BG)</td>
           <td style="padding: 8px;">OFF</td>
           <td style="padding: 8px;">ON</td>
           <td style="padding: 8px;">OFF</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">Subcortex (SUB)</td>
           <td style="padding: 8px;">ON</td>
           <td style="padding: 8px;">OFF</td>
           <td style="padding: 8px;">OFF</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">Abnormality (ABN)</td>
           <td style="padding: 8px;">ON</td>
           <td style="padding: 8px;">OFF</td>
           <td style="padding: 8px;">OFF</td>
       </tr>
   </table>

.. note::

    Unless otherwise specified, ``--harp`` uses the default fiber tracking parameters in Trekker, e.g., **minlength** = 0, **maxlength** = infinite.

|

**Modifying behavior**

The default behavior can be modified using specific flags. These flags adjust the region-specific rules to accommodate different tracking requirements.

.. list-table:: Flags for modifying the behavior
    :header-rows: 1

    * - Flag
      - Description
      - Effect
    * - ``--intracortical``
      - Performs tractography also within gray matter (GM).
      - Enables seeding in gray matter, disables stopping after entry, and enables stopping before exit.
    * - ``--cranial``
      - Performs tractography also outside of the brain (BG), which can be used for cranial nerve tracking.
      - Enables seeding in background, disables stopping after entry, and enables stopping before exit.
    * - ``--subcortical_deadend``
      - Streamlines are truncated before they exit subcortical regions (SUB), which is the convention in [Smith2012]_.
      - Enables stopping before exit for subcortical regions.
    * - ``--abnormality_deadend``
      - Streamlines are truncated before they exit abnormality regions (ABN).
      - Enables stopping before exit for abnormality regions.

A flag gives an error if the segmentation does not have its region, e.g., ``--abnormality_deadend`` requires ABN.

.. Important::

    - ``--intracortical`` and ``--cranial`` options only set anatomical constraints in order to obtain the streamlines confining to these regions. These options do not apply dedicated fiber tracking algorithms to obtain high-quality streamlines.

    - For intracortical tractography, it is crucial to have high-quality diffusion data with sufficient spatial resolution and signal-to-noise ratio (SNR). Additionally, advanced modeling techniques such as multi-shell acquisitions and higher-order diffusion models may be necessary to accurately capture the complex fiber orientations within the cortex with tuned parameters used for fiber tracking.    

    - For tractography outside of the brain (cranial), it is important to make sure that FODs are properly estimated in these regions. High-quality data and appropriate modeling techniques are essential for reliable results. Fiber tracking parameters may also need to be adjusted to account for the different diffusion characteristics in these areas.



.. note::

    - Abnormality (ABN) region is optional. This region can be included to represent tumours or other lesions if they are present. Please use ``prepHarp``'s ``--abnormality`` option to include this region. If not provided, the related rules are ignored.

**References**

.. [Smith2012] `Smith RE, Tournier JD, Calamante F, Connelly A. "Anatomically-constrained tractography: improved diffusion MRI streamlines tractography through effective use of anatomical information." Neuroimage. 2012 Sep 1;62(3):1924-38. <https://doi.org/10.1016/j.neuroimage.2012.06.005>`__
.. [Yeh2017] `Yeh, C.H., Smith, R.E., Dhollander, T. and Connelly, A. "Mesh-based anatomically-constrained tractography for effective tracking termination and structural connectome construction."" In Proc ISMRM (Vol. 58). <https://cds.ismrm.org/protected/17MProceedings/PDFfiles/0058.html>`__