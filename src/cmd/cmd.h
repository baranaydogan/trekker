#pragma once 

#include "conf/config.h"
#include "conf/auxiliary.h"
#include "conf/imageTypes.h"

void addColor(CLI::App* app);

#ifdef ENABLE_AUTOENCODER
#include "conf/autoencoder_helper.h"
void autoencoder_cmd(CLI::App* app);
void autoencoder_decode(CLI::App* app);
void autoencoder_encode(CLI::App* app);
void autoencoder_findClusterCenters(CLI::App* app);
void autoencoder_modelTest(CLI::App* app);
void autoencoder_matcher(CLI::App* app);
void autoencoder_finder(CLI::App* app);
void autoencoder_decode_predictor(CLI::App* app);
void autoencoder_pairwise(CLI::App* app);
#endif

void convert(CLI::App* app);
void derivative_cmd(CLI::App* app);
void derivative_index2surface(CLI::App* app);
void derivative_proc(CLI::App* app);
void derivative_recon(CLI::App* app);
void diff(CLI::App* app);
void dMRI_cmd(CLI::App* app);
void dMRI_recon(CLI::App* app);
void dMRI_recon_transhi2015(CLI::App* app);
void fieldExport(CLI::App* app);
void fieldImport(CLI::App* app);
void fieldRemove(CLI::App* app);
void filter(CLI::App* app);
void harp(CLI::App* app);
void image_cmd(CLI::App* app);
void image_crop(CLI::App* app);
void image_isosurface(CLI::App* app);
void image_map2surf(CLI::App* app);
void image_map2track(CLI::App* app);
void image_math(CLI::App* app);
void image_pad(CLI::App* app);
void image_resample(CLI::App* app);
void image_sf2sh(CLI::App* app);
void image_sh2sf(CLI::App* app);
void info(CLI::App* app);
void merge(CLI::App* app);
void prepHarp(CLI::App* app);
void prepSuperpeaks(CLI::App* app);
void purifibre(CLI::App* app);
void report(CLI::App* app);
void resample(CLI::App* app);
void select(CLI::App* app);
void surface_cmd(CLI::App* app);
void surface_splitConnectedComponents(CLI::App* app);
void surface_extractFSannotTable(CLI::App* app);
void surface_shiftVerticesBetweenSurfaces(CLI::App* app);
void surface_removeVertices(CLI::App* app);
void surface_selectVertices(CLI::App* app);
void surface_replaceVertices(CLI::App* app);
void surface_remesh(CLI::App* app);
void surface_repair(CLI::App* app);
void surface_smooth(CLI::App* app);
void surface_flipNorm(CLI::App* app);
void surface_inflate(CLI::App* app);
void surface_splitWithPlane(CLI::App* app);
void surface_map2image(CLI::App* app);
void surface_calcFiberFlux(CLI::App* app);
void surface_curvature(CLI::App* app);
void track(CLI::App* app);
std::vector<std::string> joinTrackValues(const std::vector<std::string>& args); // Joins the values of track options, e.g. "0.001 0.01" becomes "0.001,0.01"
void track2img(CLI::App* app);
void track2surf(CLI::App* app);
void transform(CLI::App* app);
