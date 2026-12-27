Tutorial
========

Example
--------

Trekker does not have a graphical user interface. In order to use it, you need to run the :code:`trekker` executable in a terminal. Running :code:`trekker` alone shows the manual for the executable.

The example below shows probably the simplest approach to obtain a whole brain tractogram using trekker.

::

   ./trekker track \
        FOD.nii.gz \
        --seed WHITEMATTER.nii.gz \
        --seed_count 1000 \
        --output OUTPUT.vtk

Here, ``FOD.nii.gz`` is the input FOD image, ``WHITEMATTER.nii.gz`` is the image that shows where streamlines start, 1000 is the number of streamlines to compute, and ``OUTPUT.vtk`` is the output tractogram.

``track`` sets all unspecified parameters to default values which are indicated in the `command description <../commands/track.html>`__; however the user must provide the following:

- **FOD image**

- **seed**

- **a seed count**, **seed density** or **time limit**: the **--seed_count** or **--seed_density** options specify the number of streamlines to compute. Streamlines that are discarded are not counted. If none of the two parameters were specified then the **--runTimeLimit** option must be used to limit the duration of tracking. Tracking stops either when the required number of streamlines are reconstructed or the time limit is reached, whichever comes first. When tracking stops due to time limit, all the streamlines that are computed so far are written to the disk.

During tracking, Trekker displays information on the terminal screen showing the parameters as well as the progress.


.. note::

	Trekker does not require input nifti files to be in the same image space, i.e., spatial dimensions of the FOD image can be 100x100x100 and the seed image can be 128x128x60. As long as images are in the same physical space (based on nifti sform), Trekker will handle nifti files with different headers. This is valid also for images used to specify pathway rules.


Basic tips
----------

To save time, start with tracking a small number of streamlines with default parameters. You can see the default values for your dataset on your terminal screen.

Trekker's default parameter combinations generally result with good coverage of fiber bundles with well organized streamlines. However by adjusting the parameters you can improve the results. Basically you can go towards two directions:

  | **i.** make the streamlines more organized, this could come with loss of bundle coverage
  | **ii.** cover more of the bundle, then you could lose the organization of streamlines

To go towards direction i:

  | **1.** decrease *stepSize*
  | **2.** increase *probeLength*
  | **3.** increase *minRadiusOfCurvature*
  | **4.** increase *minDataSupport*

Doing the opposite will go towards direction **ii**. Try small adjustments for all the parameters rather than making a large modification for a single parameter.

.. figure:: ../figures/parameters_effect.svg
    :width: 100%
    :alt: Effect of the tracking parameters

    The optic radiation with three sets of parameters, 700 streamlines each. Left: *stepSize* 0.02, *probeLength* 0.6, *minRadiusOfCurvature* 1.25 and *minDataSupport* 0.1. Right: 0.05, 0.15, 0.4 and 0.01.


.. tip::

  **Default streamline maxLength in Trekker is infinite**

  This was done simply because it is not possible to estimate the maximum streamline length from input images. So please always adjust this parameter according to your application.


Advanced tips
-------------

Below are some tips for tracking connections in healthy adult human brains that are typically acquired with voxel dimensions around 1.25-2 mm isotropic. (The values mentioned below might not apply to other types of brains but the relationships between parameters still hold.)

.. figure:: ../figures/parameters.svg
    :width: 100%
    :alt: Parameters of the parallel transport tracker

    The main tracking parameters.

- Try to use small a **stepSize**. This value can be 0.05 or below. With higher values, bundle organization will be compromised.

- **minRadiusOfCurvature** values between 0.5-1 mm are generally sufficient for tracking connections in the adult human brain. While the default *minRadiusOfCurvature* is half the voxel size, you might want to go lower than this if you are after bundles which have sharp turns.

- In PTT algorithm, **probeLength** is a very important parameter. Try to make sure that this value does not exceed *minRadiusOfCurvature*. Notice that 2*pi*minRadiusOfCurvature is the smallest circle one can track and *probeLength* shouldn't trace a long part of it. A very long *probeLength* could lead the tracker to make loops or take sharp, incorrect turns at crossing fiber arrangements. A *probeLength* value about half of *minRadiusOfCurvature* is adequate.

- We designed PTT to preserve topographic organization of connections. So one can use pretty low **minDataSupport** values such as 0.025 or even 0.01 without losing much from streamline organization. This allows to get better coverage of the fiber bundles or help track intricate and challenging connections. You may however need to provide good anatomical constraints to reduce false positives.

- If you have problems with data quality, set the **probeRadius** to the value used for *minRadiusOfCurvature*. Using a topographically organized cylindrical probe model is particularly effective to mitigate noise in FOD. However, this will slow down the tracking.

- If you have luxurious computational resources, you can increase **probeQuality** and **probeCount** to improve the probe model and fiber tracking results.

- For large tractograms, use an NVIDIA GPU with **--useCuda**, and use **--useFastInsideTest** if there are surfaces in the pathway rules. See the `command description <../commands/track.html>`__ for details.


Visualizing results
-------------------

- Trekker can save tractograms in **.trx**, **.tck** and binary formatted **.vtk** files. Below, we use **.vtk** files.

- All streamlines are saved in the physical coordinate space (based on sform fetched from the header of input FOD nifti).

- **.vtk** files can be visualized using several third party software including `Paraview <https://www.paraview.org/>`__, `3DSlicer <https://www.slicer.org/>`__ and `Qit <http://cabeen.io/qitwiki>`__.

Paraview interface is very simple to use and it provides professional 3D rendering capability. Trekker output can be visualized simply by dragging and dropping the **.vtk** file into Paraview window.

The figure below shows the left optic radiation of the Human Connectome Project (HCP) subject 100307:

.. figure:: ../figures/tubes.svg
    :width: 100%
    :alt: Streamlines as tubes

    Streamlines with a solid color (left) and with the colors of directions (right): red is left-right, green is front-back and blue is up-down.

To make similar images with Paraview:

- **Tubes:** Paraview shows streamlines as thin lines by default. To show them as tubes, go to Filters->Search, write "tube" in the search box and press enter. Tubes have shading, which makes the 3D shape of the bundles much easier to see. Large tractograms need a lot of memory with tubes, so use :doc:`select <../commands/select>` to take a part of the streamlines first.

- **Colors of directions:** Paraview uses a solid color by default. Write the colors of directions with the :doc:`addColor <../commands/addColor>` command. ``track`` doesn't write them, to save disk space. Then select *RGB* as the coloring option in Paraview, and make sure that **Map Scalars** is **not** selected.
