#pragma once 

#include "conf/config.h"
#include "conf/auxiliary.h"

void addColor(CLI::App* app);
#ifdef ENABLE_AUTOENCODER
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
void diff(CLI::App* app);
void dMRI_cmd(CLI::App* app);
void dMRI_recon(CLI::App* app);
void dMRI_recon_transhi2015(CLI::App* app);
void fieldExport(CLI::App* app);
void fieldImport(CLI::App* app);
void fieldRemove(CLI::App* app);
void filter(CLI::App* app);
void harp(CLI::App* app);
void img2track(CLI::App* app);
void info(CLI::App* app);
void merge(CLI::App* app);
void prepXact(CLI::App* app);
void purifibre(CLI::App* app);
void resample(CLI::App* app);
void select(CLI::App* app);
void track(CLI::App* app);
void track2img(CLI::App* app);
void track2surf(CLI::App* app);
void transform(CLI::App* app);

void funStreamlineFilter(CLI::App* app);
void shuffle_tract(CLI::App* app);
