harp
====

labels streamlines based on their end points and trajectories

HARP (Hierarchical Anatomical Refinement of Pathways) [Leserri2026]_ [Leserri2024]_ can be used to identify and filter out implausible streamlines that are likely to be false positives, as well as to classify plausible streamlines based on the regions that they connect.

The classification is performed in two levels:

- **L1** identifies implausible streamlines that either enter cerebrospinal fluid (CSF) or terminate in white matter, i.e., have an end that is not in gray matter (cortical or cerebellar), subcortical regions or brain stem.

- **L2** classifies L1 plausible streamlines based on the regions that they connect. Some of these are labelled as implausible because of their trajectories, e.g., when both ends are in the gray matter of the left hemisphere but the streamline enters the white matter of the right hemisphere.

|

**Usage**

.. code-block:: bash

    ./trekker harp [OPTIONS] <input_tractogram> <xact> <out_labels>

|

**Positionals**

- `<input_tractogram> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk, .tck, .trk)

- `<xact> TEXT:FILE REQUIRED`
  Combined xact surface mesh file created with :doc:`prepXact` (.vtk). It must be in the same space as the tractogram.

- `<out_labels> TEXT REQUIRED`
  Output uint16 type binary file that contains the detailed class labels for each streamline.

|

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--out_coarse_labels TEXT</td>
           <td style="padding: 8px;">Output uint16 type binary file that contains the coarse class labels for each streamline.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--out_counts TEXT</td>
           <td style="padding: 8px;">Output CSV file with harp counts and log values.</td>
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

**Examples**

.. code-block:: bash

    # Write the detailed and coarse labels, and the number of streamlines in each class
    ./trekker harp tractogram.trx xact.vtk labels.bin --out_coarse_labels coarse_labels.bin --out_counts counts.csv

    # Select only the L2 plausible streamlines
    ./trekker select tractogram.trx L2_plausible.trx --label coarse_labels.bin,4

.. note::

    If you intend to use HARP on whole-brain tractograms that were obtained with other tools, e.g., MRtrix ACT tractograms, please first use the :doc:`filter` command with the ``--xact`` option. This trims the ends of the streamlines so that HARP can classify the end points correctly.

    .. code-block:: bash

        ./trekker filter MRtrix_ACT.tck --output tractogram.trx --xact xact.vtk
        ./trekker harp tractogram.trx xact.vtk labels.bin

|

**Coarse class labels**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Label</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Class</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">1</td>
           <td style="padding: 8px;">L1 implausible</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">2</td>
           <td style="padding: 8px;">L1 plausible (not written in the output, since these streamlines always have one of the L2 labels below)</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">3</td>
           <td style="padding: 8px;">L2 implausible</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">4</td>
           <td style="padding: 8px;">L2 plausible</td>
       </tr>
   </table>

|

**Detailed class labels**

LN_GM, RN_GM: left and right gray matter; L_SUB, R_SUB: left and right subcortical regions; CER_GM: cerebellar gray matter; BS: brain stem; LN_WM, RN_WM, CER_WM: left, right and cerebellar white matter. See the `XACT guide <../guide/XACT.html>`__ for the regions.

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Label</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Class</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">1</td>
           <td style="padding: 8px;">L2_LN_GM___LN_GM</td>
           <td style="padding: 8px;">Both ends are in LN_GM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">2</td>
           <td style="padding: 8px;">L2_LN_GM___RN_GM</td>
           <td style="padding: 8px;">Connects LN_GM and RN_GM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">3</td>
           <td style="padding: 8px;">L2_LN_GM___L_SUB</td>
           <td style="padding: 8px;">Connects LN_GM and L_SUB</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">4</td>
           <td style="padding: 8px;">L2_LN_GM___R_SUB</td>
           <td style="padding: 8px;">Connects LN_GM and R_SUB</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">5</td>
           <td style="padding: 8px;">L2_LN_GM___CER_GM</td>
           <td style="padding: 8px;">Connects LN_GM and CER_GM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">6</td>
           <td style="padding: 8px;">L2_LN_GM___BS</td>
           <td style="padding: 8px;">Connects LN_GM and BS</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">7</td>
           <td style="padding: 8px;">L2_RN_GM___RN_GM</td>
           <td style="padding: 8px;">Both ends are in RN_GM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">8</td>
           <td style="padding: 8px;">L2_RN_GM___L_SUB</td>
           <td style="padding: 8px;">Connects RN_GM and L_SUB</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">9</td>
           <td style="padding: 8px;">L2_RN_GM___R_SUB</td>
           <td style="padding: 8px;">Connects RN_GM and R_SUB</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">10</td>
           <td style="padding: 8px;">L2_RN_GM___CER_GM</td>
           <td style="padding: 8px;">Connects RN_GM and CER_GM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">11</td>
           <td style="padding: 8px;">L2_RN_GM___BS</td>
           <td style="padding: 8px;">Connects RN_GM and BS</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">12</td>
           <td style="padding: 8px;">L2_L_SUB___L_SUB</td>
           <td style="padding: 8px;">Both ends are in L_SUB</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">13</td>
           <td style="padding: 8px;">L2_L_SUB___R_SUB</td>
           <td style="padding: 8px;">Connects L_SUB and R_SUB</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">14</td>
           <td style="padding: 8px;">L2_L_SUB___CER_GM</td>
           <td style="padding: 8px;">Connects L_SUB and CER_GM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">15</td>
           <td style="padding: 8px;">L2_L_SUB___BS</td>
           <td style="padding: 8px;">Connects L_SUB and BS</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">16</td>
           <td style="padding: 8px;">L2_R_SUB___R_SUB</td>
           <td style="padding: 8px;">Both ends are in R_SUB</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">17</td>
           <td style="padding: 8px;">L2_R_SUB___CER_GM</td>
           <td style="padding: 8px;">Connects R_SUB and CER_GM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">18</td>
           <td style="padding: 8px;">L2_R_SUB___BS</td>
           <td style="padding: 8px;">Connects R_SUB and BS</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">19</td>
           <td style="padding: 8px;">L2_CER_GM___CER_GM</td>
           <td style="padding: 8px;">Both ends are in CER_GM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">20</td>
           <td style="padding: 8px;">L2_CER_GM___BS</td>
           <td style="padding: 8px;">Connects CER_GM and BS</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">21</td>
           <td style="padding: 8px;">L2_BS___BS</td>
           <td style="padding: 8px;">Both ends are in BS</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">22</td>
           <td style="padding: 8px;">L2_implausible_trj1</td>
           <td style="padding: 8px;">Both ends are in RN_GM, but enters LN_WM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">23</td>
           <td style="padding: 8px;">L2_implausible_trj2</td>
           <td style="padding: 8px;">Both ends are in LN_GM, but enters RN_WM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">24</td>
           <td style="padding: 8px;">L2_implausible_trj3</td>
           <td style="padding: 8px;">Connects LN_GM and BS, but enters RN_WM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">25</td>
           <td style="padding: 8px;">L2_implausible_trj4</td>
           <td style="padding: 8px;">Connects RN_GM and BS, but enters LN_WM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">26</td>
           <td style="padding: 8px;">L2_implausible_trj5</td>
           <td style="padding: 8px;">Both ends are in RN_GM, but enters BS</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">27</td>
           <td style="padding: 8px;">L2_implausible_trj6</td>
           <td style="padding: 8px;">Both ends are in LN_GM, but enters BS</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">28</td>
           <td style="padding: 8px;">L2_implausible_trj7</td>
           <td style="padding: 8px;">Connects LN_GM and RN_GM, but enters BS</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">29</td>
           <td style="padding: 8px;">L2_implausible_trj8</td>
           <td style="padding: 8px;">Both ends are in BS, but enters LN_WM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">30</td>
           <td style="padding: 8px;">L2_implausible_trj9</td>
           <td style="padding: 8px;">Both ends are in BS, but enters RN_WM</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">31</td>
           <td style="padding: 8px;">L2_implausible_trj10</td>
           <td style="padding: 8px;">Both ends are in BS, but enters CER_WM</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">32</td>
           <td style="padding: 8px;">L1_implausible_CSF_entry_and_WM_termination</td>
           <td style="padding: 8px;">Enters CSF, and has an end that is not in any of the regions above</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">33</td>
           <td style="padding: 8px;">L1_implausible_CSF_entry</td>
           <td style="padding: 8px;">Enters CSF</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">34</td>
           <td style="padding: 8px;">L1_implausible_WM_termination</td>
           <td style="padding: 8px;">Has an end that is not in any of the regions above</td>
       </tr>
   </table>

|

**References**

.. [Leserri2026] Leserri S, Rockland K.S., Aydogan D.B., "HARP: Hierarchical anatomical refinement of pathways for whole-brain tractography" (under review) 2026
.. [Leserri2024] `Leserri S, Aydogan D.B., "HARP: Hierarchical anatomical refinement of pathways in tractography", Proceedings of the 32nd Annual Meeting of the International Society of Magnetic Resonance in Medicine (ISMRM) 2024 <https://doi.org/10.58530/2024/2160>`__
