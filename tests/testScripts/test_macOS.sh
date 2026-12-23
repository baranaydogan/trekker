#!/bin/bash

# Requires LLVM and libomp
llvm_prefix=$(brew --prefix llvm@18)
libomp_prefix=$(brew --prefix libomp)

if ! brew list | grep -q "llvm@18"; then
  brew install llvm@18
fi

if ! brew list | grep -q "libomp"; then
  brew install libomp
fi

# Set environment variables for this script
export PATH="${llvm_prefix}/bin:$PATH"
export LDFLAGS="-L${llvm_prefix}/lib -L${libomp_prefix}/lib"
export OpenMP_omp_LIBRARY="${libomp_prefix}/lib/libomp.dylib"


# Make sure trekker_macOS is executable
trekker=./trekker_macOS

chmod +x ${trekker}

# --- Configuration ---
test_data_dir="../testData"
results_dir="testResults"

# Input files
FOD="$test_data_dir/FOD.nii.gz"
WBT="$test_data_dir/WBT.vtk"
L_LGN_IMG="$test_data_dir/L_LGN.nii.gz"
L_LGN_SURF="$test_data_dir/L_LGN.vtk"
L_V1_IMG="$test_data_dir/L_V1.nii.gz"
L_V1_SURF="$test_data_dir/L_V1.vtk"

# Output files
out_track2img="$results_dir/track2img.nii.gz"
out_track2surf="$results_dir/track2surf.vtk"
out_track="$results_dir/track.vtk"
out_filter_1_img="$results_dir/filter_1_img.vtk"
out_filter_1_surf="$results_dir/filter_1_surf.vtk"
out_filter_2_img="$results_dir/filter_2_img.vtk"
out_filter_2_surf="$results_dir/filter_2_surf.vtk"
out_purifibre="$results_dir/purifibre.vtk"

# TRX output files
out_wbt_trx="$results_dir/wbt.trx"
out_wbt_100_trx="$results_dir/wbt_100.trx"
out_wbt_colored_trx="$results_dir/wbt_colored.trx"
out_wbt_colored_50_trx="$results_dir/wbt_colored_50.trx"
out_wbt_field_trx="$results_dir/wbt_field.trx"
out_wbt_field_50_trx="$results_dir/wbt_field_50.trx"
out_weights_bin="$results_dir/weights.bin"
out_weights_csv="$results_dir/weights.csv"

# Results of all checks are collected in this file
export TREKKER_TEST_RESULTS="$results_dir/check_results.txt"

# --- Function to run Trekker. It counts as a failed check if Trekker crashes or doesn't finish ---
run_trekker() {
  python3 check_output.py finishes "${trekker}" "$@"
}

# --- Function to display file information ---
display_file_info() {
  local file="$1"

  if [ -z "$file" ]; then
    echo "Error: No file specified."
    echo "Usage: $0 <file>"
    return 1
  fi

  if [ -f "$file" ]; then
    file_size=$(stat -f %z "$file")

    echo
    run_trekker info "$file"
    echo "$file size: $file_size bytes"
    echo

    return 0
  else
    echo
    echo "$file does not exist."
    echo
    return 1
  fi
}

# --- Main Script ---

# Create results directory if it doesn't exist
mkdir -p "$results_dir"
rm -f "$TREKKER_TEST_RESULTS"


echo "=========="
echo "===Test 1: Display Trekker help"
echo "=========="
echo
run_trekker

echo
echo
echo "=========="
echo "===Test 2: Display info help"
echo "=========="
echo
run_trekker info


echo
echo
echo "=========="
echo "===Test 3: Display dMRI recon help"
echo "=========="
echo
run_trekker dMRI recon


echo
echo
echo "=========="
echo "===Test 4: Display FOD image info"
echo "=========="
echo
run_trekker info "$FOD"


echo
echo
echo "=========="
echo "===Test 5: Display WBT tractogram info"
echo "=========="
echo
run_trekker info "$WBT"



echo
echo
echo "=========="
echo "===Test 6: track2img"
echo "=========="
echo
run_trekker track2img -f "$WBT" "$out_track2img" -v quiet

display_file_info "$out_track2img"





echo
echo
echo "=========="
echo "===Test 7: track"
echo "=========="
echo
run_trekker track -f "$FOD" \
  --seed "$L_LGN_SURF" \
  --seed_trials 100 \
  --seed_count 1000 \
  --pathway stop_before_exit_A "$L_LGN_SURF" \
  --pathway require_entry_B "$L_V1_SURF" \
  --pathway stop_before_exit_B "$L_V1_SURF" \
  --maxlength 120 \
  --output "$out_track" \
  --verbose quiet

display_file_info "$out_track"



echo
echo
echo "=========="
echo "===Test 8: seedless filter with images"
echo "=========="
echo

run_trekker filter -f "$WBT" \
  --pathway require_entry "$L_LGN_IMG" \
  --pathway require_entry "$L_V1_IMG" \
  --maxlength 120 \
  --output "$out_filter_1_img" \
  --verbose quiet

display_file_info "$out_filter_1_img"



echo
echo
echo "=========="
echo "===Test 9: seedless filter with surfaces"
echo "=========="
echo

run_trekker filter -f "$WBT" \
  --pathway require_entry "$L_LGN_SURF" \
  --pathway require_entry "$L_V1_SURF" \
  --maxlength 120 \
  --output "$out_filter_1_surf" \
  --verbose quiet

display_file_info "$out_filter_1_surf"



echo
echo
echo "=========="
echo "===Test 10: seeded filter with images"
echo "=========="
echo
run_trekker filter -f "$WBT" \
  --seed "$L_LGN_IMG" \
  --seed_trials 100 \
  --pathway stop_before_exit_A "$L_LGN_IMG" \
  --pathway require_entry_B "$L_V1_IMG" \
  --pathway stop_before_exit_B "$L_V1_IMG" \
  --maxlength 120 \
  --output "$out_filter_2_img" \
  --verbose quiet

display_file_info "$out_filter_2_img"



echo
echo
echo "=========="
echo "===Test 11: seeded filter with surfaces"
echo "=========="
echo
run_trekker filter -f "$WBT" \
  --seed "$L_LGN_SURF" \
  --seed_trials 100 \
  --pathway stop_before_exit_A "$L_LGN_SURF" \
  --pathway require_entry_B "$L_V1_SURF" \
  --pathway stop_before_exit_B "$L_V1_SURF" \
  --maxlength 120 \
  --output "$out_filter_2_surf" \
  --verbose quiet

display_file_info "$out_filter_2_surf"


echo
echo
echo "=========="
echo "===Test 12: track2surf"
echo "=========="
echo
run_trekker track2surf -f "$out_filter_2_surf" "$L_V1_SURF" "$out_track2surf" dens --feature streamlineDensity -v quiet

display_file_info "$out_track2surf"


echo
echo
echo "=========="
echo "===Test 13: purifibre"
echo "=========="
echo
run_trekker purifibre -f -p 10 "$out_filter_1_surf" "$out_purifibre" -v quiet

display_file_info "$out_purifibre"




echo
echo
echo "=========="
echo "===Test 14: Convert WBT.vtk to TRX format"
echo "=========="
echo
run_trekker convert -f "$WBT" "$out_wbt_trx" -v quiet

display_file_info "$out_wbt_trx"


echo
echo
echo "=========="
echo "===Test 15: Select a 100-streamline subset (TRX -> TRX)"
echo "=========="
echo
run_trekker select -f "$out_wbt_trx" "$out_wbt_100_trx" --ordered 1 100 -v quiet

display_file_info "$out_wbt_100_trx"


echo
echo
echo "=========="
echo "===Test 16: Display TRX file info (should show format and streamline count)"
echo "=========="
echo
run_trekker info "$out_wbt_100_trx"


echo
echo
echo "=========="
echo "===Test 17: Add color to TRX (DPV field; exercises SIGSEGV fix)"
echo "=========="
echo
run_trekker addColor -f "$out_wbt_100_trx" "$out_wbt_colored_trx" -v quiet

display_file_info "$out_wbt_colored_trx"

echo
echo "--- TRX info after addColor (should show RGB DPV field) ---"
run_trekker info "$out_wbt_colored_trx"


echo
echo
echo "=========="
echo "===Test 18: Select TRX -> TRX with DPV field (verify field is forwarded)"
echo "=========="
echo
run_trekker select -f "$out_wbt_colored_trx" "$out_wbt_colored_50_trx" --ordered 1 50 -v quiet

display_file_info "$out_wbt_colored_50_trx"

echo
echo "--- TRX info after select (RGB DPV field should still be present) ---"
run_trekker info "$out_wbt_colored_50_trx"


echo
echo
echo "=========="
echo "===Test 19: Import a DPS weight field into TRX"
echo "=========="
echo
python3 -c "import struct; f=open('$out_weights_bin','wb'); [f.write(struct.pack('f', i*0.01+1.0)) for i in range(100)]; f.close(); print('Created 100 float32 weights')"
cp "$out_wbt_100_trx" "$out_wbt_field_trx"
run_trekker fieldImport "$out_wbt_field_trx" "$out_weights_bin" STREAMLINE float 1 weight -v quiet

echo
echo "--- TRX info after fieldImport (should show 'weight' DPS field) ---"
run_trekker info "$out_wbt_field_trx"


echo
echo
echo "=========="
echo "===Test 20: Select TRX -> TRX with DPS field (verify DPS is forwarded)"
echo "=========="
echo
run_trekker select -f "$out_wbt_field_trx" "$out_wbt_field_50_trx" --ordered 1 50 -v quiet

display_file_info "$out_wbt_field_50_trx"

echo
echo "--- TRX info after select (weight DPS field should still be present) ---"
run_trekker info "$out_wbt_field_50_trx"


echo
echo
echo "=========="
echo "===Test 21: Export DPS field from TRX"
echo "=========="
echo
run_trekker fieldExport -f "$out_wbt_field_50_trx" "$out_weights_csv" --fields weight -v quiet

if [ -f "$out_weights_csv" ]; then
  line_count=$(wc -l < "$out_weights_csv")
  echo "Exported weight CSV line count: $line_count (expected 51: 1 header + 50 values)"
else
  echo "ERROR: $out_weights_csv was not created"
fi


echo
echo
echo "=========="
echo "===Test 22: Remove DPS field from TRX"
echo "=========="
echo
run_trekker fieldRemove "$out_wbt_field_trx" weight -v quiet

echo
echo "--- TRX info after fieldRemove (weight DPS field should be gone) ---"
run_trekker info "$out_wbt_field_trx"


echo
echo
echo "=========="
echo "===Test 23: Surface convert (vtk -> gii -> vtk)"
echo "=========="
echo
run_trekker convert -f "$L_LGN_SURF" "$results_dir/surf_LGN.gii" -v quiet
run_trekker convert -f "$results_dir/surf_LGN.gii" "$results_dir/surf_LGN.vtk" -v quiet

display_file_info "$results_dir/surf_LGN.gii"
display_file_info "$results_dir/surf_LGN.vtk"


echo
echo
echo "=========="
echo "===Test 24: Surface merge, diff, and splitConnectedComponents (one file for each component of the merged mesh)"
echo "=========="
echo
run_trekker merge -f "$results_dir/surf_merged.vtk" --include "$L_LGN_SURF" "$L_V1_SURF" -v quiet
run_trekker diff -f "$results_dir/surf_merged.vtk" "$L_LGN_SURF" --out_diff "$results_dir/surf_diff.vtk" -v quiet
run_trekker surface splitConnectedComponents -f "$results_dir/surf_merged.vtk" "$results_dir/surf_component" -v quiet

display_file_info "$results_dir/surf_merged.vtk"
display_file_info "$results_dir/surf_diff.vtk"
display_file_info "$results_dir/surf_component_1.vtk"
display_file_info "$results_dir/surf_component_2.vtk"


echo
echo
echo "=========="
echo "===Test 25: Surface remesh, smooth, and repair"
echo "=========="
echo
run_trekker surface remesh -f "$L_V1_SURF" "$results_dir/surf_remesh.vtk" --vertexCount 1000 -v quiet
run_trekker surface smooth -f "$results_dir/surf_remesh.vtk" "$results_dir/surf_smooth.vtk" -i 5 -v quiet
run_trekker surface repair -f "$L_V1_SURF" "$results_dir/surf_repair.vtk" --singleClosed -v quiet

display_file_info "$results_dir/surf_remesh.vtk"
display_file_info "$results_dir/surf_smooth.vtk"
display_file_info "$results_dir/surf_repair.vtk"


echo
echo
echo "=========="
echo "===Test 26: Surface inflate, shiftVerticesBetweenSurfaces, flipNorm, and replaceVertices"
echo "=========="
echo
run_trekker surface inflate -f "$L_LGN_SURF" "$results_dir/surf_inflate.vtk" -i 1 -v quiet
run_trekker surface shiftVerticesBetweenSurfaces -f "$L_LGN_SURF" "$results_dir/surf_inflate.vtk" "$results_dir/surf_shift.vtk" -s 0.5 -v quiet
run_trekker surface flipNorm -f "$L_LGN_SURF" "$results_dir/surf_flip.vtk" -v quiet
run_trekker surface replaceVertices -f "$results_dir/surf_flip.vtk" "$results_dir/surf_inflate.vtk" -v quiet

display_file_info "$results_dir/surf_inflate.vtk"
display_file_info "$results_dir/surf_shift.vtk"
display_file_info "$results_dir/surf_flip.vtk"


echo
echo
echo "=========="
echo "===Test 27: Surface splitWithPlane"
echo "=========="
echo
run_trekker surface splitWithPlane -f "$L_LGN_SURF" "$results_dir/surf_front.vtk" "$results_dir/surf_behind.vtk" --point -23 -22 -5 --normal 0 0 1 -v quiet

display_file_info "$results_dir/surf_front.vtk"
display_file_info "$results_dir/surf_behind.vtk"


echo
echo
echo "=========="
echo "===Test 28: Surface curvature, fieldExport, fieldImport, fieldRemove, selectVertices, and removeVertices"
echo "=========="
echo
cp "$L_LGN_SURF" "$results_dir/surf_fields.vtk"
run_trekker surface curvature "$results_dir/surf_fields.vtk" cur -v quiet
run_trekker fieldExport -f "$results_dir/surf_fields.vtk" "$results_dir/surf_cur_H.txt" --fields cur_H --skipFieldNames -v quiet
run_trekker fieldImport "$results_dir/surf_fields.vtk" "$results_dir/surf_cur_H.txt" VERTEX float 1 imported --isASCII -v quiet
run_trekker fieldRemove "$results_dir/surf_fields.vtk" cur_K -v quiet
run_trekker surface selectVertices -f "$results_dir/surf_fields.vtk" "$results_dir/surf_select.vtk" --field imported --range 0.18 1000 -v quiet
run_trekker surface removeVertices -f "$results_dir/surf_fields.vtk" "$results_dir/surf_remove.vtk" --field imported --range 0.18 1000 -v quiet

echo
echo "--- The following should give an error because the cur_K field was removed ---"
run_trekker fieldExport -f "$results_dir/surf_fields.vtk" "$results_dir/surf_cur_K.txt" --fields cur_K
display_file_info "$results_dir/surf_select.vtk"
display_file_info "$results_dir/surf_remove.vtk"


echo
echo
echo "=========="
echo "===Test 29: Surface map2image"
echo "=========="
echo
run_trekker surface map2image -f "$L_LGN_SURF" "$results_dir/surf_mask.nii.gz" --mode mask -v quiet
run_trekker surface map2image -f "$L_LGN_SURF" "$results_dir/surf_pvf.nii.gz" --mode pvf --voxDim 0.5 -v quiet

display_file_info "$results_dir/surf_mask.nii.gz"
display_file_info "$results_dir/surf_pvf.nii.gz"


echo
echo
echo "=========="
echo "===Test 30: Surface calcFiberFlux (flux values should be between 0 and 1, so all 402 vertices should be selected)"
echo "=========="
echo
cp "$L_LGN_SURF" "$results_dir/surf_flux.vtk"
run_trekker surface calcFiberFlux "$results_dir/surf_flux.vtk" "$FOD" flux -v quiet
run_trekker surface selectVertices -f "$results_dir/surf_flux.vtk" "$results_dir/surf_flux_select.vtk" --field vertex_flux --range 0 1 -v quiet

display_file_info "$results_dir/surf_flux_select.vtk"


echo
echo
echo "=========="
echo "===Test 31: Display help of all commands (there should be one usage line for each command)"
echo "=========="
echo
for command in addColor convert diff dMRI fieldExport fieldImport fieldRemove filter harp image info merge prepHarp prepSuperpeaks purifibre resample select surface track track2img track2surf transform; do
  run_trekker $command | grep "Usage:"
done


# Outputs of the following tests are written in an empty folder, so that existing files don't affect the checks
# Each check prints either PASSED or FAILED
out_dir="$results_dir/checked"
rm -rf "${results_dir:?}/checked"
mkdir -p "$out_dir"
python3 make_test_inputs.py "$test_data_dir" "$out_dir/inputs"


echo
echo
echo "=========="
echo "===Test 32: Tractogram conversion between all file formats"
echo "=========="
echo
run_trekker convert "$test_data_dir/random_1K.vtk" "$out_dir/conv.tck" -v error
run_trekker convert "$out_dir/conv.tck" "$out_dir/conv.trk" --reference "$test_data_dir/FOD.nii.gz" -v error
run_trekker convert "$out_dir/conv.trk" "$out_dir/conv_trk.vtk" --reference "$test_data_dir/FOD.nii.gz" -v error
run_trekker convert "$test_data_dir/random_1K.vtk" "$out_dir/conv_ascii.vtk" --ascii -v error
run_trekker convert "$out_dir/conv_ascii.vtk" "$out_dir/conv_binary.vtk" -v error
run_trekker convert "$test_data_dir/random_1K.vtk" "$out_dir/conv.trx" --dtype float32 --reference "$test_data_dir/FOD.nii.gz" -v error
python3 check_output.py points "$trekker" "$out_dir/conv.tck" 155729
python3 check_output.py points "$trekker" "$out_dir/conv.trk" 155729
python3 check_output.py points "$trekker" "$out_dir/conv_trk.vtk" 155729
python3 check_output.py points "$trekker" "$out_dir/conv_ascii.vtk" 155729
python3 check_output.py points "$trekker" "$out_dir/conv_binary.vtk" 155729
python3 check_output.py points "$trekker" "$out_dir/conv.trx" 155729
echo "--- The following should display a message about the missing reference image ---"
run_trekker convert "$test_data_dir/random_1K.vtk" "$out_dir/conv_noref.trk" -v error
python3 check_output.py missing "$out_dir/conv_noref.trk"


echo
echo
echo "=========="
echo "===Test 33: Existing files are not overwritten without --force"
echo "=========="
echo
cp "$test_data_dir/random_1K.vtk" "$out_dir/keep.vtk"
echo "--- The following two commands should give an error ---"
run_trekker convert "$out_dir/conv.tck" "$out_dir/keep.vtk" -v error
python3 check_output.py same "$test_data_dir/random_1K.vtk" "$out_dir/keep.vtk"
run_trekker diff "$test_data_dir/random_1K.vtk" "$out_dir/conv.tck" --out_diff "$out_dir/keep.vtk" -v error
python3 check_output.py same "$test_data_dir/random_1K.vtk" "$out_dir/keep.vtk"
run_trekker convert "$out_dir/conv.tck" "$out_dir/keep.vtk" --force -v error
python3 check_output.py exists "$out_dir/keep.vtk"


echo
echo
echo "=========="
echo "===Test 34: select with --selection, --label, --random, and --ordered"
echo "=========="
echo
run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/sel_mask.vtk" --selection "$out_dir/inputs/selection.uint8" -v error
run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/sel_label.vtk" --label "$out_dir/inputs/labels.uint16,3,7" -v error
run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/sel_random.vtk" --random 100 -v error
run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/sel_first.vtk" --ordered 1 400 -v error
run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/sel_last.vtk" --ordered 401 1000 -v error
run_trekker select "$out_dir/conv.trx" "$out_dir/sel_mask.trx" --selection "$out_dir/inputs/selection.uint8" -v error
python3 check_output.py count "$trekker" "$out_dir/sel_mask.vtk" 250
python3 check_output.py count "$trekker" "$out_dir/sel_label.vtk" 200
python3 check_output.py count "$trekker" "$out_dir/sel_random.vtk" 100
python3 check_output.py count "$trekker" "$out_dir/sel_first.vtk" 400
python3 check_output.py count "$trekker" "$out_dir/sel_last.vtk" 600
python3 check_output.py points "$trekker" "$out_dir/sel_mask.trx" 42371


echo
echo
echo "=========="
echo "===Test 35: merge, with a wildcard, --exclude, and .trx input"
echo "=========="
echo
run_trekker convert "$out_dir/sel_first.vtk" "$out_dir/sel_first.trx" -v error
run_trekker merge "$out_dir/merge.vtk" --include "$out_dir/sel_first.vtk" "$out_dir/sel_last.vtk" -v error
run_trekker merge "$out_dir/merge_wildcard.vtk" --include "$out_dir/sel_*.vtk" --exclude "$out_dir/sel_mask.vtk" "$out_dir/sel_label.vtk" "$out_dir/sel_random.vtk" -v error
run_trekker merge "$out_dir/merge_trx.vtk" --include "$out_dir/sel_first.trx" "$out_dir/sel_last.vtk" -v error
python3 check_output.py count "$trekker" "$out_dir/merge.vtk" 1000
python3 check_output.py count "$trekker" "$out_dir/merge_wildcard.vtk" 1000
python3 check_output.py count "$trekker" "$out_dir/merge_trx.vtk" 1000


echo
echo
echo "=========="
echo "===Test 36: diff"
echo "=========="
echo
run_trekker diff "$test_data_dir/random_1K.vtk" "$out_dir/sel_first.vtk" --out_diff "$out_dir/diff_different.vtk" --out_same "$out_dir/diff_same.vtk" -v error
python3 check_output.py count "$trekker" "$out_dir/diff_different.vtk" 600
python3 check_output.py count "$trekker" "$out_dir/diff_same.vtk" 400


echo
echo
echo "=========="
echo "===Test 37: resample with --stepSize and --stepCount"
echo "=========="
echo
run_trekker resample "$test_data_dir/random_1K.vtk" "$out_dir/resample_size.vtk" --stepSize 1 -v error
run_trekker resample "$test_data_dir/random_1K.vtk" "$out_dir/resample_count.vtk" --stepCount 20 -v error
python3 check_output.py count "$trekker" "$out_dir/resample_size.vtk" 1000
python3 check_output.py points "$trekker" "$out_dir/resample_size.vtk" 145000 146500
python3 check_output.py points "$trekker" "$out_dir/resample_count.vtk" 20000


echo
echo
echo "=========="
echo "===Test 38: transform and its inverse"
echo "=========="
echo
run_trekker transform "$test_data_dir/random_1K.vtk" "$out_dir/inputs/transform.txt" "$out_dir/transform_txt.vtk" -v error
run_trekker transform "$test_data_dir/random_1K.vtk" "$out_dir/inputs/transform.mat" "$out_dir/transform_mat.vtk" -v error
run_trekker transform "$out_dir/transform_txt.vtk" "$out_dir/inputs/transform.txt" "$out_dir/transform_back.vtk" --invert -v error
run_trekker diff "$out_dir/transform_back.vtk" "$test_data_dir/random_1K.vtk" --out_same "$out_dir/transform_back_same.vtk" -v error
run_trekker diff "$out_dir/transform_txt.vtk" "$test_data_dir/random_1K.vtk" --out_same "$out_dir/transform_txt_same.vtk" -v error
python3 check_output.py same "$out_dir/transform_txt.vtk" "$out_dir/transform_mat.vtk"
python3 check_output.py count "$trekker" "$out_dir/transform_back_same.vtk" 1000
python3 check_output.py count "$trekker" "$out_dir/transform_txt_same.vtk" 0
echo "--- The following should give an error because .trk output is not supported. It should not crash. ---"
run_trekker transform "$test_data_dir/random_1K.vtk" "$out_dir/inputs/transform.txt" "$out_dir/transform.trk" -v error
python3 check_output.py missing "$out_dir/transform.trk"


echo
echo
echo "=========="
echo "===Test 39: Streamline and point fields of .vtk tractograms"
echo "=========="
echo
cp "$test_data_dir/random_1K.vtk" "$out_dir/fields.vtk"
run_trekker fieldImport "$out_dir/fields.vtk" "$out_dir/inputs/ids.int" STREAMLINE int 1 id -v error
run_trekker fieldImport "$out_dir/fields.vtk" "$out_dir/inputs/weights_2.float" STREAMLINE float 1 weight -v error
run_trekker fieldImport "$out_dir/fields.vtk" "$out_dir/inputs/point_ids.int" POINT int 1 pointId -v error
run_trekker fieldExport "$out_dir/fields.vtk" "$out_dir/fields_streamline.csv" --fields id,weight -v error
run_trekker fieldExport "$out_dir/fields.vtk" "$out_dir/fields_point.csv" --fields pointId --skipFieldNames -v error
run_trekker select "$out_dir/fields.vtk" "$out_dir/fields_select.vtk" --ordered 1 10 -v error
python3 check_output.py field "$trekker" "$out_dir/fields.vtk" id
python3 check_output.py field "$trekker" "$out_dir/fields.vtk" weight
python3 check_output.py field "$trekker" "$out_dir/fields.vtk" pointId
python3 check_output.py lines "$out_dir/fields_streamline.csv" 1001
python3 check_output.py lines "$out_dir/fields_point.csv" 155729
python3 check_output.py field "$trekker" "$out_dir/fields_select.vtk" id
run_trekker fieldRemove "$out_dir/fields.vtk" weight -v error
python3 check_output.py nofield "$trekker" "$out_dir/fields.vtk" weight
python3 check_output.py field "$trekker" "$out_dir/fields.vtk" id
echo "--- Importing the same values from a text file should give the same field ---"
cp "$test_data_dir/random_1K.vtk" "$out_dir/fields_ascii.vtk"
run_trekker fieldImport "$out_dir/fields_ascii.vtk" "$out_dir/inputs/ids.txt" STREAMLINE int 1 id --isASCII -v error
run_trekker fieldExport "$out_dir/fields.vtk" "$out_dir/fields_id.csv" --fields id -v error
run_trekker fieldExport "$out_dir/fields_ascii.vtk" "$out_dir/fields_ascii_id.csv" --fields id -v error
python3 check_output.py same "$out_dir/fields_id.csv" "$out_dir/fields_ascii_id.csv"
run_trekker addColor "$test_data_dir/random_1K.vtk" "$out_dir/color.vtk" -v error
run_trekker fieldExport "$out_dir/color.vtk" "$out_dir/color.csv" --fields RGB -v error
python3 check_output.py field "$trekker" "$out_dir/color.vtk" RGB
python3 check_output.py lines "$out_dir/color.csv" 155730


echo
echo
echo "=========="
echo "===Test 40: track2img with different features, output spaces, and masks"
echo "=========="
echo
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_count.nii.gz" --feature streamlineCount -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_length.nii.gz" --feature segmentLength -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_length_weighted.nii.gz" --feature segmentLength --weights "$out_dir/inputs/weights_2.float" -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_DEC.nii.gz" --feature DEC_segmentLength -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_DEC_weighted.nii.gz" --weights "$out_dir/inputs/weights_2.float" -v error
echo "--- The following should give an error, because weights can't be used with streamline counts ---"
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_count_weighted.nii.gz" --feature streamlineCount --weights "$out_dir/inputs/weights_2.float" -v error
python3 check_output.py missing "$out_dir/img_count_weighted.nii.gz"
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_template.nii.gz" --feature segmentLength --template "$test_data_dir/L_LGN.nii.gz" --templateUpsample 2 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_bbox.nii.gz" --feature segmentLength --bbox -10 10 -10 10 -10 10 2 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_voxDim.nii.gz" --feature segmentLength --voxDim 2 3 4 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_mask.nii.gz" --feature segmentLength --template "$test_data_dir/L_LGN.nii.gz" --mask "$test_data_dir/L_LGN_mask.nii.gz" --maskLabel 1 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_smooth.nii.gz" --feature segmentLength --voxDim 4 --anisotropicSmoothing 2 10 -v error
python3 check_output.py sum "$out_dir/img_count.nii.gz" 100000 300000
python3 check_output.py sum "$out_dir/img_length.nii.gz" 142000 142400
python3 check_output.py sum "$out_dir/img_length_weighted.nii.gz" 284000 284800
python3 check_output.py sum "$out_dir/img_DEC.nii.gz" 213000 213900
python3 check_output.py sum "$out_dir/img_DEC_weighted.nii.gz" 426000 427800
python3 check_output.py sum "$out_dir/img_template.nii.gz" 142000 142400
python3 check_output.py sum "$out_dir/img_bbox.nii.gz" 100 1000
python3 check_output.py sum "$out_dir/img_voxDim.nii.gz" 142000 142400
python3 check_output.py sum "$out_dir/img_mask.nii.gz" 1 100
python3 check_output.py exists "$out_dir/img_smooth.nii.gz"


echo
echo
echo "=========="
echo "===Test 41: track2img with spherical functions and harmonics, and image map2track"
echo "=========="
echo
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/sph.nii.gz" --feature segmentLength --voxDim 4 --SF 7 --SF_smoothing 15 --SH 4 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/sph_weighted.nii.gz" --feature segmentLength --voxDim 4 --SF 7 --weights "$out_dir/inputs/weights_2.float" -v error
python3 check_output.py sum "$out_dir/sph.nii.gz" 142000 142400
python3 check_output.py sum "$out_dir/sph_weighted.nii.gz" 284000 284800
python3 check_output.py exists "$out_dir/sph_SH.nii.gz" "$out_dir/sph_smooth.nii.gz" "$out_dir/sph_smooth_SH.nii.gz"
run_trekker image map2track "$test_data_dir/L_LGN_mask.nii.gz" "$test_data_dir/random_1K.vtk" "$out_dir/map2track.float" -v error
run_trekker image map2track "$test_data_dir/FOD.nii.gz" "$test_data_dir/random_1K.vtk" "$out_dir/map2track_4D.float" -v error
run_trekker image map2track "$test_data_dir/FOD.nii.gz" "$test_data_dir/random_1K.vtk" "$out_dir/map2track_SH.float" --SH -v error
run_trekker image map2track "$out_dir/sph.nii.gz" "$test_data_dir/random_1K.vtk" "$out_dir/map2track_SF.float" --SF --SF_smoothing 10 -v error
echo "--- Expected sizes are 4 bytes x number of points x number of values at each point ---"
python3 check_output.py size "$out_dir/map2track.float" 622916
python3 check_output.py size "$out_dir/map2track_4D.float" 9343740
python3 check_output.py size "$out_dir/map2track_SH.float" 622916
python3 check_output.py size "$out_dir/map2track_SF.float" 622916


echo
echo
echo "=========="
echo "===Test 42: track2surf with all features"
echo "=========="
echo
run_trekker track2surf "$test_data_dir/WBT.vtk" "$test_data_dir/L_V1.vtk" "$out_dir/surf_map.vtk" dens --feature streamlineDensity -v error
run_trekker track2surf "$test_data_dir/WBT.vtk" "$out_dir/surf_map.vtk" "$out_dir/surf_map2.vtk" count --feature streamlineCount -v error
run_trekker track2surf "$test_data_dir/WBT.vtk" "$out_dir/surf_map2.vtk" "$out_dir/surf_map3.vtk" angle --feature contactAngle -v error
run_trekker track2surf "$test_data_dir/WBT.vtk" "$out_dir/surf_map3.vtk" "$out_dir/surf_map4.vtk" dir --feature contactDirection -v error
echo "--- The last surface should have the fields for all the features. contactDirection has three values. ---"
run_trekker fieldExport "$out_dir/surf_map4.vtk" "$out_dir/surf_map_face.csv" --fields face_dens,face_count,face_angle,face_dir -v error
run_trekker fieldExport "$out_dir/surf_map4.vtk" "$out_dir/surf_map_vertex.csv" --fields vertex_dens,vertex_count,vertex_angle,vertex_dir -v error
python3 check_output.py lines "$out_dir/surf_map_face.csv" 8269
python3 check_output.py lines "$out_dir/surf_map_vertex.csv" 4135


echo
echo
echo "=========="
echo "===Test 43: purifibre with all options"
echo "=========="
echo
run_trekker purifibre "$test_data_dir/random_1K.vtk" "$out_dir/purifibre.vtk" --purify 10 --trim 20 --voxDim 5 --anisotropicSmoothing 2 10 --sphericalSmoothing 10 --save_fico "$out_dir/purifibre_fico.vtk" -v error
python3 check_output.py count "$trekker" "$out_dir/purifibre.vtk" 900
python3 check_output.py count "$trekker" "$out_dir/purifibre_fico.vtk" 1000
python3 check_output.py field "$trekker" "$out_dir/purifibre_fico.vtk" FICO


echo
echo
echo "=========="
echo "===Test 44: filter with different pathway rules"
echo "=========="
echo
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_enter.vtk" -p require_entry "$test_data_dir/L_V1.vtk" --saveDiscarded "$out_dir/f_enter_discarded.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_not_enter.vtk" -p discard_if_enters "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_exit.vtk" -p require_exit "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_not_exit.vtk" -p discard_if_exits "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_end.vtk" -p require_end_inside_A "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_not_end.vtk" -p discard_if_ends_inside "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_both.vtk" -p require_entry "$test_data_dir/L_LGN.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -v error
echo "--- Each pair should add up to 100000, which is the number of streamlines in the input ---"
python3 check_output.py count "$trekker" "$out_dir/f_enter.vtk" 3265 3275
python3 check_output.py count "$trekker" "$out_dir/f_enter_discarded.vtk" 96725 96735
python3 check_output.py count "$trekker" "$out_dir/f_not_enter.vtk" 96725 96735
python3 check_output.py count "$trekker" "$out_dir/f_exit.vtk" 2379 2389
python3 check_output.py count "$trekker" "$out_dir/f_not_exit.vtk" 97611 97621
python3 check_output.py count "$trekker" "$out_dir/f_end.vtk" 1820 1830
python3 check_output.py count "$trekker" "$out_dir/f_not_end.vtk" 98170 98180
python3 check_output.py count "$trekker" "$out_dir/f_both.vtk" 625 635


echo
echo
echo "=========="
echo "===Test 45: filter with different region definitions"
echo "=========="
echo
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_sphere.vtk" -p require_entry -27,-23,-3,5 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_label.vtk" -p require_entry "$test_data_dir/L_LGN_mask.nii.gz" label 1 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_pvf.vtk" -p require_entry "$test_data_dir/L_V1.nii.gz" pvf -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_2D.vtk" -p require_entry "$test_data_dir/L_V1.vtk" 2D -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_res.vtk" -p require_entry "$test_data_dir/L_V1.vtk" 0.5 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_flip.vtk" -p require_entry "$test_data_dir/L_V1.vtk" flipNormals -v error
python3 check_output.py count "$trekker" "$out_dir/r_sphere.vtk" 1650 1662
python3 check_output.py count "$trekker" "$out_dir/r_label.vtk" 1908 1920
python3 check_output.py count "$trekker" "$out_dir/r_pvf.vtk" 4617 4629
python3 check_output.py count "$trekker" "$out_dir/r_2D.vtk" 3197 3207
python3 check_output.py count "$trekker" "$out_dir/r_res.vtk" 3265 3275
python3 check_output.py count "$trekker" "$out_dir/r_flip.vtk" 2323 2333
echo "--- Regions defined with a field of the surface, with a label file, and with a disc on the surface ---"
cp "$test_data_dir/L_LGN.vtk" "$out_dir/LGN_label.vtk"
run_trekker fieldImport "$out_dir/LGN_label.vtk" "$out_dir/inputs/vert_ones.int" VERTEX int 1 label -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_field.vtk" -p require_entry "$out_dir/LGN_label.vtk" label,1 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_file.vtk" -p require_entry "$test_data_dir/L_LGN.vtk" "$out_dir/inputs/vert_ones.int,VERT,int,1" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_file_float.vtk" -p require_entry "$test_data_dir/L_LGN.vtk" "$out_dir/inputs/vert_ones.float,VERT,float,1" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_file_face.vtk" -p require_entry "$test_data_dir/L_LGN.vtk" "$out_dir/inputs/face_density.txt,FACE,ascii,1" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_disc.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -10,-80,5,10 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_disc_file.vtk" -p require_entry "$test_data_dir/L_V1.vtk" "$out_dir/inputs/disc.int,VERT,int,1" -v error
python3 check_output.py count "$trekker" "$out_dir/r_field.vtk" 1486 1496
python3 check_output.py count "$trekker" "$out_dir/r_file.vtk" 1486 1496
python3 check_output.py count "$trekker" "$out_dir/r_file_float.vtk" 1486 1496
python3 check_output.py count "$trekker" "$out_dir/r_file_face.vtk" 1486 1496
python3 check_output.py count "$trekker" "$out_dir/r_disc.vtk" 1380 1392
python3 check_output.py samecount "$trekker" "$out_dir/r_disc.vtk" "$out_dir/r_disc_file.vtk"
echo "--- The following should give an error, because the second region does not exist ---"
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_unknown.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -p require_entry "$out_dir/unknown.xyz" -v error
python3 check_output.py missing "$out_dir/r_unknown.vtk"


echo
echo
echo "=========="
echo "===Test 46: filter with length, output, and seed options"
echo "=========="
echo
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/o_min.vtk" --minlength 50 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/o_max.vtk" --maxlength 50 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/o_maxOut.vtk" -p require_entry "$test_data_dir/L_V1.vtk" --maxOut 100 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/o_oneSided.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_trials 10 --oneSided -p require_entry "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/o_skipSeed.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_trials 10 --oneSided --skipSeed -p require_entry "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/o_inOrder.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_trials 10 --inOrder -p require_entry_A "$test_data_dir/L_V1.vtk" -p require_exit_A "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/o_stop.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_trials 10 -p stop_at_entry_A "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/o_stopAtMax.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_trials 10 --maxlength 50 --stopAtMax -v error
python3 check_output.py count "$trekker" "$out_dir/o_min.vtk" 65988 65998
python3 check_output.py count "$trekker" "$out_dir/o_max.vtk" 34002 34012
python3 check_output.py count "$trekker" "$out_dir/o_maxOut.vtk" 100
python3 check_output.py count "$trekker" "$out_dir/o_oneSided.vtk" 600 640
python3 check_output.py count "$trekker" "$out_dir/o_skipSeed.vtk" 1 640
python3 check_output.py count "$trekker" "$out_dir/o_inOrder.vtk" 400 500
python3 check_output.py count "$trekker" "$out_dir/o_stop.vtk" 1470 1500
python3 check_output.py count "$trekker" "$out_dir/o_stopAtMax.vtk" 1470 1500


echo
echo
echo "=========="
echo "===Test 47: track with different output formats and the json file"
echo "=========="
echo
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/t_vtk.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/t_tck.tck" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/t_trx.trx" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/t_ascii.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --ascii -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/t_seedIndex.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --saveSeedIndexField -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/t_write.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --writeStepSize 2 -v error
python3 check_output.py count "$trekker" "$out_dir/t_vtk.vtk" 190 200
python3 check_output.py json "$out_dir/t_vtk.json"
python3 check_output.py count "$trekker" "$out_dir/t_tck.tck" 190 200
python3 check_output.py count "$trekker" "$out_dir/t_trx.trx" 190 200
python3 check_output.py count "$trekker" "$out_dir/t_ascii.vtk" 190 200
python3 check_output.py field "$trekker" "$out_dir/t_seedIndex.vtk" seedIndex
python3 check_output.py count "$trekker" "$out_dir/t_write.vtk" 190 200


echo
echo
echo "=========="
echo "===Test 48: track with different seed definitions"
echo "=========="
echo
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_sphere.vtk" --seed -27,-23,-3,2 --seed_count 100 --seed_trials 10 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_image.vtk" --seed "$test_data_dir/L_LGN.nii.gz" --seed_count 100 --seed_trials 10 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_discard.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --discard_seed -27,-23,0,4 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_face.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_faceDensity "$out_dir/inputs/face_density.txt" ascii -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_vert.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_vertDensity "$out_dir/inputs/vert_ones.int" int -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_field.vtk" --seed "$out_dir/LGN_label.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_fieldDensity label -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_norm.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_useSurfNorm -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_density.vtk" --seed "$test_data_dir/L_LGN.nii.gz" --seed_density 1 --seed_trials 10 -v error
echo "--- Seeding densities that are zero everywhere should not give any streamlines ---"
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_face_zero.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_faceDensity "$out_dir/inputs/face_zeros.txt" ascii -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/s_vert_zero.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_vertDensity "$out_dir/inputs/vert_zeros.int" int -v error
python3 check_output.py count "$trekker" "$out_dir/s_sphere.vtk" 90 100
python3 check_output.py count "$trekker" "$out_dir/s_image.vtk" 90 100
python3 check_output.py count "$trekker" "$out_dir/s_discard.vtk" 190 200
python3 check_output.py count "$trekker" "$out_dir/s_face.vtk" 90 100
python3 check_output.py count "$trekker" "$out_dir/s_vert.vtk" 90 100
python3 check_output.py count "$trekker" "$out_dir/s_field.vtk" 90 100
python3 check_output.py count "$trekker" "$out_dir/s_norm.vtk" 80 100
python3 check_output.py count "$trekker" "$out_dir/s_density.vtk" 900 1100
python3 check_output.py count "$trekker" "$out_dir/s_face_zero.vtk" 0
python3 check_output.py count "$trekker" "$out_dir/s_vert_zero.vtk" 0


echo
echo
echo "=========="
echo "===Test 49: track with pathway options"
echo "=========="
echo
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/p_length.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --minlength 20 --maxlength 60 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/p_stopAtMax.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --maxlength 20 --stopAtMax -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/p_skipSeed.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --oneSided --skipSeed -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/p_discard.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 -p discard_if_enters "$test_data_dir/L_V1.vtk" -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/p_inOrder.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --inOrder -p require_entry_A "$test_data_dir/L_V1.vtk" -p require_exit_A "$test_data_dir/L_V1.vtk" -v error
echo "--- Filtering the outputs with the same options should not remove any streamlines ---"
run_trekker filter "$out_dir/p_length.vtk" -o "$out_dir/p_length_out.vtk" --minlength 19 --maxlength 61 -v error
run_trekker filter "$out_dir/p_stopAtMax.vtk" -o "$out_dir/p_stopAtMax_out.vtk" --maxlength 21 -v error
run_trekker filter "$out_dir/p_discard.vtk" -o "$out_dir/p_discard_out.vtk" -p discard_if_enters "$test_data_dir/L_V1.vtk" -v error
python3 check_output.py samecount "$trekker" "$out_dir/p_length.vtk" "$out_dir/p_length_out.vtk"
python3 check_output.py samecount "$trekker" "$out_dir/p_stopAtMax.vtk" "$out_dir/p_stopAtMax_out.vtk"
python3 check_output.py count "$trekker" "$out_dir/p_skipSeed.vtk" 180 200
python3 check_output.py samecount "$trekker" "$out_dir/p_discard.vtk" "$out_dir/p_discard_out.vtk"
python3 check_output.py count "$trekker" "$out_dir/p_inOrder.vtk" 100 200


echo
echo
echo "=========="
echo "===Test 50: track with algorithm, sampling, and probe parameters"
echo "=========="
echo
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/a_step.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --stepSize 0.1 --minRadiusOfCurvature 1 --minDataSupport 0.1 --dataSupportExponent 2 --ignoreWeakLinks 0.01 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/a_order.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --orderOfDirections xYZ -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/a_nodisc.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --dontDiscretizeFod -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/a_sampling.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --maxEstInterval 2 --initMaxEstTrials 50 --propMaxEstTrials 20 --maxSamplingPerStep 100 --samplingQuality 4 -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/a_best.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --useBestAtInit -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/a_legacy.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --useLegacySampling -v error
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/a_probe.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --probeLength 0.5 --probeRadius 0.3 --probeCount 3 --probeQuality 5 -v error
python3 check_output.py count "$trekker" "$out_dir/a_step.vtk" 180 200
python3 check_output.py count "$trekker" "$out_dir/a_order.vtk" 180 200
python3 check_output.py count "$trekker" "$out_dir/a_nodisc.vtk" 180 200
python3 check_output.py count "$trekker" "$out_dir/a_sampling.vtk" 180 200
python3 check_output.py count "$trekker" "$out_dir/a_best.vtk" 180 200
python3 check_output.py count "$trekker" "$out_dir/a_legacy.vtk" 180 200
python3 check_output.py count "$trekker" "$out_dir/a_probe.vtk" 180 200


echo
echo
echo "=========="
echo "===Test 51: dMRI reconstruction of a small phantom"
echo "=========="
echo
run_trekker dMRI recon tran_shi_2015 "$out_dir/inputs/dMRI.nii.gz" "$out_dir/recon_FOD.nii.gz" "$out_dir/recon_tissue.nii.gz" --mask "$out_dir/inputs/dMRI_mask.nii.gz" --gradient "$out_dir/inputs/dMRI.bval" "$out_dir/inputs/dMRI.bvec" --order 4 -v error
python3 check_output.py exists "$out_dir/recon_FOD.nii.gz" "$out_dir/recon_tissue.nii.gz"
run_trekker info "$out_dir/recon_FOD.nii.gz"


echo
echo
echo "=========="
echo "===Test 52: autoencoder encode, decode, modelTest, and findClusterCenters"
echo "=========="
echo
if ${trekker} --help | grep -q autoencoder; then
  run_trekker autoencoder modelTest "$test_data_dir/random_1K.vtk" --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
  run_trekker autoencoder encode "$test_data_dir/random_1K.vtk" "$out_dir/ae.bin" --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
  run_trekker autoencoder decode "$out_dir/ae.bin" "$out_dir/ae.vtk" --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
  run_trekker autoencoder decode "$out_dir/ae.bin" "$out_dir/ae_resampled.vtk" --resampleStepSize 1 --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
  echo "--- Latent representations have 2 x 64 float values for each streamline ---"
  python3 check_output.py size "$out_dir/ae.bin" 512000
  python3 check_output.py points "$trekker" "$out_dir/ae.vtk" 256000
  python3 check_output.py points "$trekker" "$out_dir/ae_resampled.vtk" 130000 160000
  run_trekker autoencoder findClusterCenters "$out_dir/ae.bin" "$out_dir/ae_centers.clc" --closestStreamlines "$out_dir/ae_closest.bin" --maxDist 100 --distScaler 0.079 --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
  run_trekker autoencoder decode "$out_dir/ae_centers.clc" "$out_dir/ae_centers.vtk" --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
  run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/ae_closest.vtk" --selection "$out_dir/ae_closest.bin" -v error
  python3 check_output.py count "$trekker" "$out_dir/ae_centers.vtk" 50 300
  python3 check_output.py count "$trekker" "$out_dir/ae_closest.vtk" 50 300
  echo "--- The following should give an error, because the latent dimension of the model is 64 ---"
  run_trekker autoencoder encode "$test_data_dir/random_1K.vtk" "$out_dir/ae_wrong.bin" --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 32 0 float --useCPU -v error
  python3 check_output.py missing "$out_dir/ae_wrong.bin"
  mkdir -p "$out_dir/ae_folder"
  cp "$out_dir/sel_first.vtk" "$out_dir/ae_folder/first.vtk"
  cp "$out_dir/sel_last.vtk" "$out_dir/ae_folder/last.vtk"
  run_trekker autoencoder encode "$out_dir/ae_folder" "$out_dir/ae_folder_latent" --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
  run_trekker autoencoder decode "$out_dir/ae_folder_latent" "$out_dir/ae_folder_decoded" --vtk --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
  python3 check_output.py count "$trekker" "$out_dir/ae_folder_decoded/first.vtk" 400
  python3 check_output.py count "$trekker" "$out_dir/ae_folder_decoded/last.vtk" 600
else
  echo "Skipped, because Trekker is built without the autoencoder"
fi


echo
echo
echo "=========="
echo "===Test 53: inputs are not overwritten when they are also given as the output"
echo "=========="
echo
run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/same_vtk.vtk" --ordered 1 500 -v error
cp "$out_dir/same_vtk.vtk" "$out_dir/same_vtk_copy.vtk"
run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/same_tck.tck" --ordered 1 500 -v error
cp "$out_dir/same_tck.tck" "$out_dir/same_tck_copy.tck"
run_trekker select "$test_data_dir/random_1K.vtk" "$out_dir/same_trx.trx" --ordered 1 500 -v error
cp "$out_dir/same_trx.trx" "$out_dir/same_trx_copy.trx"
python3 check_output.py fails "$trekker" convert "$out_dir/same_vtk.vtk" "$out_dir/same_vtk.vtk" -f
python3 check_output.py fails "$trekker" resample "$out_dir/same_vtk.vtk" "$out_dir/same_vtk.vtk" --stepSize 1 -f
python3 check_output.py fails "$trekker" select "$out_dir/same_vtk.vtk" "$out_dir/same_vtk.vtk" --ordered 1 50 -f
python3 check_output.py fails "$trekker" purifibre "$out_dir/same_vtk.vtk" "$out_dir/same_vtk.vtk" -f
python3 check_output.py fails "$trekker" filter "$out_dir/same_vtk.vtk" -o "$out_dir/same_vtk.vtk" --minlength 50 -f
python3 check_output.py fails "$trekker" merge "$out_dir/same_vtk.vtk" --include "$out_dir/same_vtk.vtk" "$test_data_dir/random_1K.vtk" -f
python3 check_output.py same "$out_dir/same_vtk.vtk" "$out_dir/same_vtk_copy.vtk"
python3 check_output.py fails "$trekker" convert "$out_dir/same_tck.tck" "$out_dir/same_tck.tck" -f
python3 check_output.py fails "$trekker" resample "$out_dir/same_tck.tck" "$out_dir/same_tck.tck" --stepSize 1 -f
python3 check_output.py fails "$trekker" select "$out_dir/same_tck.tck" "$out_dir/same_tck.tck" --ordered 1 50 -f
python3 check_output.py fails "$trekker" purifibre "$out_dir/same_tck.tck" "$out_dir/same_tck.tck" -f
python3 check_output.py fails "$trekker" filter "$out_dir/same_tck.tck" -o "$out_dir/same_tck.tck" --minlength 50 -f
python3 check_output.py fails "$trekker" merge "$out_dir/same_tck.tck" --include "$out_dir/same_tck.tck" "$test_data_dir/random_1K.vtk" -f
python3 check_output.py same "$out_dir/same_tck.tck" "$out_dir/same_tck_copy.tck"
python3 check_output.py fails "$trekker" convert "$out_dir/same_trx.trx" "$out_dir/same_trx.trx" -f
python3 check_output.py fails "$trekker" resample "$out_dir/same_trx.trx" "$out_dir/same_trx.trx" --stepSize 1 -f
python3 check_output.py fails "$trekker" select "$out_dir/same_trx.trx" "$out_dir/same_trx.trx" --ordered 1 50 -f
python3 check_output.py fails "$trekker" purifibre "$out_dir/same_trx.trx" "$out_dir/same_trx.trx" -f
python3 check_output.py fails "$trekker" filter "$out_dir/same_trx.trx" -o "$out_dir/same_trx.trx" --minlength 50 -f
python3 check_output.py fails "$trekker" merge "$out_dir/same_trx.trx" --include "$out_dir/same_trx.trx" "$test_data_dir/random_1K.vtk" -f
python3 check_output.py same "$out_dir/same_trx.trx" "$out_dir/same_trx_copy.trx"
python3 check_output.py fails "$trekker" diff "$out_dir/same_vtk.vtk" "$test_data_dir/random_1K.vtk" --out_diff "$out_dir/same_vtk.vtk" -f
python3 check_output.py fails "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/same_vtk.vtk" --seed "$out_dir/same_vtk.vtk" --seed_count 10 -f
python3 check_output.py same "$out_dir/same_vtk.vtk" "$out_dir/same_vtk_copy.vtk"
echo "--- Output is not an input here, so it should be overwritten ---"
python3 check_output.py runs "$trekker" convert "$out_dir/same_vtk.vtk" "$out_dir/same_vtk_copy.vtk" -f
python3 check_output.py count "$trekker" "$out_dir/same_vtk_copy.vtk" 500


echo
echo
echo "=========="
echo "===Test 54: .trx files without streamlines"
echo "=========="
echo
run_trekker filter "$test_data_dir/random_1K.vtk" -o "$out_dir/empty.trx" --minlength 100000 -v error
python3 check_output.py exists "$out_dir/empty.trx"
python3 check_output.py count "$trekker" "$out_dir/empty.trx" 0
python3 check_output.py runs "$trekker" info "$out_dir/empty.trx"
python3 check_output.py runs "$trekker" convert "$out_dir/empty.trx" "$out_dir/empty_trx.tck"
python3 check_output.py count "$trekker" "$out_dir/empty_trx.tck" 0
python3 check_output.py runs "$trekker" convert "$out_dir/empty_trx.tck" "$out_dir/empty_tck.trx" --dtype float32
python3 check_output.py count "$trekker" "$out_dir/empty_tck.trx" 0
python3 check_output.py fails "$trekker" track2img "$out_dir/empty.trx" "$out_dir/empty.nii.gz"
python3 check_output.py runs "$trekker" track2img "$out_dir/empty.trx" "$out_dir/empty.nii.gz" --template "$test_data_dir/L_LGN.nii.gz"
python3 check_output.py runs "$trekker" merge "$out_dir/empty_merged.trx" --include "$out_dir/empty.trx" "$test_data_dir/random_1K.vtk"
python3 check_output.py count "$trekker" "$out_dir/empty_merged.trx" 1000
echo "--- An existing file should be replaced with the empty one ---"
python3 check_output.py runs "$trekker" convert "$out_dir/empty_trx.tck" "$out_dir/empty_merged.trx" -f
python3 check_output.py count "$trekker" "$out_dir/empty_merged.trx" 0


echo
echo
echo "=========="
echo "===Test 55: exit codes"
echo "=========="
echo
python3 check_output.py runs "$trekker" info "$test_data_dir/random_1K.vtk"
python3 check_output.py runs "$trekker" info "$test_data_dir/L_LGN.vtk"
python3 check_output.py runs "$trekker" convert "$test_data_dir/random_1K.vtk" "$out_dir/exit.tck"
python3 check_output.py fails "$trekker" convert "$test_data_dir/random_1K.vtk" "$out_dir/exit.tck"
python3 check_output.py fails "$trekker" convert "$test_data_dir/random_1K.vtk" "$out_dir/exit.tck" -v quiet
python3 check_output.py fails "$trekker" convert "$test_data_dir/random_1K.vtk" "$out_dir/exit.trk"
python3 check_output.py fails "$trekker" convert "$test_data_dir/random_1K.vtk" "$out_dir/exit.txt"
python3 check_output.py fails "$trekker" convert "$out_dir/does_not_exist.vtk" "$out_dir/exit.vtk"
python3 check_output.py fails "$trekker" info "$test_data_dir/models/SAE_1D_Shams_etal.pt"
python3 check_output.py fails "$trekker" fieldRemove "$test_data_dir/random_1K.vtk" doesNotExist
python3 check_output.py fails "$trekker" fieldExport "$test_data_dir/random_1K.vtk" "$out_dir/exit.txt" --fields doesNotExist
python3 check_output.py fails "$trekker" surface smooth "$test_data_dir/random_1K.vtk" "$out_dir/exit_surf.vtk"
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/exit.vtk" -p wrong_rule "$test_data_dir/L_LGN.vtk"
python3 check_output.py missing "$out_dir/exit.vtk"
echo "--- A file that is not a tractogram should give an error ---"
cp "$test_data_dir/models/SAE_1D_Shams_etal.pt" "$out_dir/corrupt.tck"
python3 check_output.py fails "$trekker" info "$out_dir/corrupt.tck"
cp "$test_data_dir/models/SAE_1D_Shams_etal.pt" "$out_dir/corrupt.vtk"
python3 check_output.py fails "$trekker" info "$out_dir/corrupt.vtk"
python3 check_output.py fails "$trekker" convert "$out_dir/corrupt.tck" "$out_dir/exit.vtk"


echo
echo
echo "=========="
echo "===Test 56: invalid sphere, disc and resolution values in rules"
echo "=========="
echo
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0,1e50
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0,10mm
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" nan,-95,0,10
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0,inf
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0,0
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" 0
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -1
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry 8,-95,0,1e50
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry 8,-95,0,10mm
python3 check_output.py fails "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/bad_rule.vtk" --seed -27,-23,-3,1e50 --seed_count 10
python3 check_output.py fails "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/bad_rule.vtk" --seed -27,-23,-3,2mm --seed_count 10
python3 check_output.py missing "$out_dir/bad_rule.vtk"
echo "--- Order of the resolution and the disc should not matter ---"
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/rule_disc_1.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -10,-80,5,10 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/rule_disc_2.vtk" -p require_entry "$test_data_dir/L_V1.vtk" 0.5 -10,-80,5,10 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/rule_disc_3.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -10,-80,5,10 0.5 -v error
python3 check_output.py count "$trekker" "$out_dir/rule_disc_1.vtk" 1380 1392
python3 check_output.py samecount "$trekker" "$out_dir/rule_disc_1.vtk" "$out_dir/rule_disc_2.vtk"
python3 check_output.py samecount "$trekker" "$out_dir/rule_disc_1.vtk" "$out_dir/rule_disc_3.vtk"


echo
echo
echo "=========="
echo "===Test 57: error messages for invalid rules and seeds"
echo "=========="
echo
python3 check_output.py message "Invalid sphere: 8,-95,0,1e50" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry 8,-95,0,1e50
python3 check_output.py message "Invalid sphere: 8,-95,0." "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry 8,-95,0
python3 check_output.py message "Unknown region: unknown.xyz" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry unknown.xyz
python3 check_output.py message "Invalid surface argument: -8,-95,0,10mm" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0,10mm
python3 check_output.py message "Invalid surface argument: label,99999999999" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry "$test_data_dir/L_V1.vtk" label,99999999999
python3 check_output.py message "Repeated or conflicting surface arguments" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry "$test_data_dir/L_V1.vtk" 0.5 0.7
python3 check_output.py message "Disc radius must be positive" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0,0
python3 check_output.py message "Surface discretization resolution must be positive" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry "$test_data_dir/L_V1.vtk" 0
python3 check_output.py message "Invalid image label or volume index: abc" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry "$test_data_dir/L_LGN_mask.nii.gz" label abc
python3 check_output.py message "Invalid image label or volume index: 1x" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry "$test_data_dir/L_LGN_mask.nii.gz" label 1x
python3 check_output.py message "Unexpected argument after the image definition: 2" "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_message.vtk" -p require_entry "$test_data_dir/L_LGN_mask.nii.gz" label 1 2
python3 check_output.py message "Invalid sphere: -27,-23,-3,2mm" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/bad_message.vtk" --seed -27,-23,-3,2mm --seed_count 10
python3 check_output.py message "Invalid surface argument: 10mm" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/bad_message.vtk" --seed "$test_data_dir/L_V1.vtk" 10mm --seed_count 10
python3 check_output.py missing "$out_dir/bad_message.vtk"


echo
echo
echo "=========="
echo "===Test 58: options and several regions for --discard_seed"
echo "=========="
echo
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_V1.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_V1.vtk" 0.5 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_LGN.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_LGN.vtk" 0.5 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_first.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_LGN.vtk" 0.5 --discard_seed "$test_data_dir/L_V1.vtk" 0.5 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_second.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_V1.vtk" 0.5 --discard_seed "$test_data_dir/L_LGN.vtk" 0.5 -v error
python3 check_output.py count "$trekker" "$out_dir/ds_V1.vtk" 1 100000
python3 check_output.py count "$trekker" "$out_dir/ds_LGN.vtk" 0
python3 check_output.py count "$trekker" "$out_dir/ds_first.vtk" 0
python3 check_output.py count "$trekker" "$out_dir/ds_second.vtk" 0
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/ds_label.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 20 --discard_seed "$test_data_dir/L_LGN_mask.nii.gz" label 7
python3 check_output.py message "Invalid surface argument" "$trekker" filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_bad.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk"
python3 check_output.py message "Invalid surface argument" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/ds_bad.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 20 --discard_seed "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk"
python3 check_output.py message "Unexpected argument after the sphere definition" "$trekker" filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_bad.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed -27,-23,0,4 -27,-23,0,2
python3 check_output.py message "Unexpected argument after the sphere definition" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/ds_bad.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 20 --discard_seed -27,-23,0,4 -27,-23,0,2
python3 check_output.py missing "$out_dir/ds_bad.vtk"


echo
echo
echo "=========="
echo "===Test 59: convert, fieldExport, fieldImport and fieldRemove with surface meshes"
echo "=========="
echo
echo "--- Surface meshes ---"
python3 check_output.py runs "$trekker" convert "$test_data_dir/L_LGN.vtk" "$out_dir/m.gii"
python3 check_output.py runs "$trekker" convert "$out_dir/m.gii" "$out_dir/m.vtk"
python3 check_output.py runs "$trekker" surface flipNorm "$out_dir/m.vtk" "$out_dir/m_flip.gii"
python3 check_output.py runs "$trekker" fieldImport "$out_dir/m.vtk" "$out_dir/inputs/vert_ones.int" VERTEX int 1 ones
python3 check_output.py runs "$trekker" fieldExport "$out_dir/m.vtk" "$out_dir/m_ones.csv" --fields ones --skipFieldNames
python3 check_output.py lines "$out_dir/m_ones.csv" 402
python3 check_output.py fails "$trekker" fieldImport "$out_dir/m.vtk" "$out_dir/inputs/vert_ones.int" VERTEX int 1 ones
python3 check_output.py runs "$trekker" fieldImport "$out_dir/m.vtk" "$out_dir/inputs/vert_ones.int" VERTEX int 1 ones -f
python3 check_output.py runs "$trekker" fieldRemove "$out_dir/m.vtk" ones
python3 check_output.py message "was not found" "$trekker" fieldRemove "$out_dir/m.vtk" ones
python3 check_output.py message "was not found" "$trekker" fieldExport "$out_dir/m.vtk" "$out_dir/m_missing.csv" --fields ones
python3 check_output.py missing "$out_dir/m_missing.csv"
echo "--- Options and formats that are not for surface meshes ---"
python3 check_output.py message "only vtk/gii are supported" "$trekker" convert "$test_data_dir/L_LGN.vtk" "$out_dir/m_bad.tck"
python3 check_output.py message "only available for tractograms" "$trekker" convert "$test_data_dir/L_LGN.vtk" "$out_dir/m_bad.vtk" --ascii
python3 check_output.py message "requires a reference image" "$trekker" convert "$test_data_dir/L_LGN.vtk" "$out_dir/m_bad.vtk" --mode FSLtoRASmm
python3 check_output.py message "requires a .mgz or .mgh reference image" "$trekker" convert "$test_data_dir/L_LGN.vtk" "$out_dir/m_bad.vtk" --mode Freesurfer2RASmm --reference "$test_data_dir/FOD.nii.gz"
python3 check_output.py message "only vtk/trx are supported" "$trekker" fieldRemove "$out_dir/m.gii" ones
python3 check_output.py message "VERTEX" "$trekker" fieldImport "$out_dir/m.vtk" "$out_dir/inputs/vert_ones.int" POINT int 1 bad
echo "--- Options that are not for tractograms ---"
cp "$test_data_dir/random_1K.vtk" "$out_dir/m_track.vtk"
python3 check_output.py message "only available for surface meshes" "$trekker" convert "$test_data_dir/random_1K.vtk" "$out_dir/m_bad.vtk" --mode FSLtoRASmm --reference "$test_data_dir/FOD.nii.gz"
python3 check_output.py message "only available for surface meshes" "$trekker" fieldImport "$out_dir/m_track.vtk" "$out_dir/inputs/ids.int" STREAMLINE int 1 id --LUT "$out_dir/inputs/ids.txt"
python3 check_output.py message "STREAMLINE" "$trekker" fieldImport "$out_dir/m_track.vtk" "$out_dir/inputs/ids.int" VERTEX int 1 id
python3 check_output.py same "$test_data_dir/random_1K.vtk" "$out_dir/m_track.vtk"
python3 check_output.py missing "$out_dir/m_bad.vtk"
echo "--- A .vtk file without streamlines is a tractogram ---"
run_trekker filter "$test_data_dir/random_1K.vtk" -o "$out_dir/m_empty.vtk" --minlength 100000 -v error
python3 check_output.py runs "$trekker" convert "$out_dir/m_empty.vtk" "$out_dir/m_empty.tck"
python3 check_output.py count "$trekker" "$out_dir/m_empty.tck" 0
echo "--- These commands are not under surface anymore ---"
python3 check_output.py fails "$trekker" surface convert "$test_data_dir/L_LGN.vtk" "$out_dir/m_bad.vtk"
python3 check_output.py fails "$trekker" surface fieldRemove "$out_dir/m.vtk" ones


echo
echo
echo "=========="
echo "===Test 60: merge and diff with surface meshes"
echo "=========="
echo
mkdir -p "$out_dir/merge_surf"
run_trekker convert "$test_data_dir/L_LGN.vtk" "$out_dir/merge_surf/a_LGN.gii" -v error
run_trekker convert "$test_data_dir/L_V1.vtk" "$out_dir/merge_surf/a_V1.vtk" -v error
cp "$test_data_dir/random_1K.vtk" "$out_dir/merge_surf/tracks.vtk"
run_trekker surface splitWithPlane "$test_data_dir/L_LGN.vtk" "$out_dir/ms_front.vtk" "$out_dir/ms_behind.vtk" --point -23 -22 -5 --normal 0 0 1 -v error
echo "--- Vertex counts are 402 and 4134 ---"
run_trekker merge "$out_dir/ms_two.vtk" --include "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk" -v error
run_trekker merge "$out_dir/ms_wildcard.vtk" --include "$out_dir/merge_surf/a_*" -v error
run_trekker merge "$out_dir/ms_exclude.vtk" --include "$out_dir/merge_surf/*" --exclude "$out_dir/merge_surf/tracks.vtk" "$out_dir/merge_surf/a_V1.vtk" -v error
run_trekker diff "$out_dir/ms_two.vtk" "$test_data_dir/L_V1.vtk" --out_diff "$out_dir/ms_diff.vtk" -v error
run_trekker merge "$out_dir/ms_glue.vtk" --include "$out_dir/ms_front.vtk" "$out_dir/ms_behind.vtk" --glue -v error
python3 check_output.py vertices "$trekker" "$out_dir/ms_two.vtk" 4536
python3 check_output.py vertices "$trekker" "$out_dir/ms_wildcard.vtk" 4536
python3 check_output.py vertices "$trekker" "$out_dir/ms_exclude.vtk" 402
python3 check_output.py vertices "$trekker" "$out_dir/ms_diff.vtk" 402
python3 check_output.py vertices "$trekker" "$out_dir/ms_glue.vtk" 530 550
echo "--- Only two surface meshes can be glued ---"
python3 check_output.py message "requires exactly two" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$out_dir/ms_front.vtk" --glue
python3 check_output.py message "requires exactly two" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$out_dir/ms_front.vtk" "$out_dir/ms_behind.vtk" "$test_data_dir/L_LGN.vtk" --glue
python3 check_output.py message "requires exactly two" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$out_dir/ms_*.vtk" --glue
python3 check_output.py message "requires exactly two" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$out_dir/ms_front.vtk" "$out_dir/ms_behind.vtk" --exclude "$test_data_dir/L_LGN.vtk" --glue
python3 check_output.py message "requires exactly two" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$out_dir/ms_front.vtk" "$out_dir/ms_front.vtk" --glue
python3 check_output.py message "requires exactly two" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$out_dir/ms_front.vtk" "$test_data_dir/random_1K.vtk" --glue
python3 check_output.py message "requires exactly two" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$test_data_dir/random_1K.vtk" "$out_dir/merge_surf/tracks.vtk" --glue
python3 check_output.py message "must be open" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk" --glue
echo "--- Other errors ---"
python3 check_output.py message "merged together" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$out_dir/merge_surf/*"
python3 check_output.py message "is also an input" "$trekker" merge "$out_dir/ms_two.vtk" --include "$out_dir/ms_two.vtk" "$test_data_dir/L_V1.vtk" -f
python3 check_output.py message "only vtk/gii are supported" "$trekker" merge "$out_dir/ms_bad.tck" --include "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk"
python3 check_output.py message "both surface meshes" "$trekker" diff "$test_data_dir/L_LGN.vtk" "$test_data_dir/random_1K.vtk" --out_diff "$out_dir/ms_bad.vtk"
python3 check_output.py message "only available for tractograms" "$trekker" diff "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk" --out_same "$out_dir/ms_bad.vtk"
python3 check_output.py message "Nothing is left" "$trekker" diff "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_LGN.vtk" --out_diff "$out_dir/ms_bad.vtk"
python3 check_output.py missing "$out_dir/ms_bad.vtk"
python3 check_output.py fails "$trekker" surface merge "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk" "$out_dir/ms_bad.vtk"
python3 check_output.py fails "$trekker" surface diff "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk" "$out_dir/ms_bad.vtk"


echo
echo
echo "=========="
echo "===Test 61: transform with surface meshes"
echo "=========="
echo
run_trekker convert "$test_data_dir/L_LGN.vtk" "$out_dir/ts_input.vtk" -v error
run_trekker fieldImport "$out_dir/ts_input.vtk" "$out_dir/inputs/vert_ones.int" VERTEX int 1 ones -v error
run_trekker transform "$out_dir/ts_input.vtk" "$out_dir/inputs/transform.txt" "$out_dir/ts_txt.vtk" -v error
run_trekker transform "$out_dir/ts_input.vtk" "$out_dir/inputs/transform.mat" "$out_dir/ts_mat.vtk" -v error
run_trekker transform "$out_dir/ts_txt.vtk" "$out_dir/inputs/transform.txt" "$out_dir/ts_back.vtk" --invert -v error
run_trekker transform "$out_dir/ts_input.vtk" "$out_dir/inputs/reflection.txt" "$out_dir/ts_reflect.vtk" -v error
run_trekker transform "$out_dir/ts_reflect.vtk" "$out_dir/inputs/reflection.txt" "$out_dir/ts_reflect_back.vtk" --invert -v error
echo "--- Bounding box of the input is -32.71 -22.36 -29.77 -16.88 -9.68 2.95 ---"
python3 check_output.py bounds "$trekker" "$out_dir/ts_txt.vtk" 26.88 39.77 -52.71 -42.36 20.32 32.95
python3 check_output.py bounds "$trekker" "$out_dir/ts_reflect.vtk" 32.36 42.71 -49.77 -36.88 20.32 32.95
python3 check_output.py bounds "$trekker" "$out_dir/ts_back.vtk" -32.71 -22.36 -29.77 -16.88 -9.68 2.95
python3 check_output.py bounds "$trekker" "$out_dir/ts_reflect_back.vtk" -32.71 -22.36 -29.77 -16.88 -9.68 2.95
python3 check_output.py same "$out_dir/ts_txt.vtk" "$out_dir/ts_mat.vtk"
python3 check_output.py vertices "$trekker" "$out_dir/ts_txt.vtk" 402
echo "--- Volume should stay positive after a reflection ---"
python3 check_output.py volume "$trekker" "$out_dir/ts_reflect.vtk" 455 459
python3 check_output.py volume "$trekker" "$out_dir/ts_txt.vtk" 455 459
echo "--- Fields should be kept ---"
python3 check_output.py runs "$trekker" fieldExport "$out_dir/ts_txt.vtk" "$out_dir/ts_ones.csv" --fields ones --skipFieldNames
python3 check_output.py lines "$out_dir/ts_ones.csv" 402
echo "--- Other formats and errors ---"
python3 check_output.py runs "$trekker" transform "$out_dir/ts_input.vtk" "$out_dir/inputs/transform.txt" "$out_dir/ts_txt.gii"
python3 check_output.py bounds "$trekker" "$out_dir/ts_txt.gii" 26.88 39.77 -52.71 -42.36 20.32 32.95
python3 check_output.py message "only vtk/gii are supported" "$trekker" transform "$out_dir/ts_input.vtk" "$out_dir/inputs/transform.txt" "$out_dir/ts_bad.tck"
python3 check_output.py message "is also an input" "$trekker" transform "$out_dir/ts_input.vtk" "$out_dir/inputs/transform.txt" "$out_dir/ts_input.vtk" -f
python3 check_output.py message "valid transform" "$trekker" transform "$out_dir/ts_input.vtk" "$out_dir/inputs/transform_invalid.txt" "$out_dir/ts_bad.vtk"
python3 check_output.py message "valid transform" "$trekker" transform "$test_data_dir/random_1K.vtk" "$out_dir/inputs/transform_invalid.txt" "$out_dir/ts_bad.vtk"
python3 check_output.py message "valid transform" "$trekker" transform "$test_data_dir/random_1K.vtk" "$out_dir/inputs/vert_ones.int" "$out_dir/ts_bad.vtk"
python3 check_output.py missing "$out_dir/ts_bad.vtk"


echo
echo
echo "=========="
echo "===Test 62: prepSuperpeaks"
echo "=========="
echo
echo "--- Both hemispheres from a Freesurfer folder ---"
python3 check_output.py runs "$trekker" prepSuperpeaks "$out_dir/inputs/fs" --out_labels "$out_dir/ps_labels.nii.gz" --out_dist "$out_dir/ps_dist.nii.gz" --out_depth "$out_dir/ps_depth.nii.gz" --out_superpeaks "$out_dir/ps_peaks.nii.gz" --out_WM_surf "$out_dir/ps_WM.vtk" --out_deepWM_surf "$out_dir/ps_deepWM.vtk"
python3 check_output.py sum "$out_dir/ps_labels.nii.gz" 53400 54400
python3 check_output.py sum "$out_dir/ps_dist.nii.gz" 86500 87500
python3 check_output.py exists "$out_dir/ps_depth.nii.gz" "$out_dir/ps_peaks.nii.gz"
python3 check_output.py vertices "$trekker" "$out_dir/ps_WM.vtk" 7800 8600
python3 check_output.py vertices "$trekker" "$out_dir/ps_deepWM.vtk" 6000 6850
echo "--- Single surface, which has half of the sums ---"
python3 check_output.py runs "$trekker" prepSuperpeaks --inp_surface "$out_dir/inputs/fs/surf/lh.white" --inp_ref_image "$out_dir/inputs/fs/mri/orig.mgz" --inp_labels "$out_dir/inputs/fs/label/lh.cortex.label" --out_labels "$out_dir/ps_lh_labels.nii.gz" --out_dist "$out_dir/ps_lh_dist.nii.gz"
python3 check_output.py sum "$out_dir/ps_lh_labels.nii.gz" 26700 27200
python3 check_output.py sum "$out_dir/ps_lh_dist.nii.gz" 43250 43750
echo "--- Errors ---"
python3 check_output.py message "No output specified" "$trekker" prepSuperpeaks "$out_dir/inputs/fs"
python3 check_output.py message "already exists" "$trekker" prepSuperpeaks "$out_dir/inputs/fs" --out_dist "$out_dir/ps_dist.nii.gz"
python3 check_output.py message "Required file not found" "$trekker" prepSuperpeaks "$out_dir/inputs" --out_labels "$out_dir/ps_bad.nii.gz"
python3 check_output.py message "does not match the surface mesh" "$trekker" prepSuperpeaks --inp_surface "$out_dir/inputs/fs/surf/lh.white" --inp_ref_image "$out_dir/inputs/fs/mri/orig.mgz" --inp_labels "$out_dir/inputs/bad.label" --out_labels "$out_dir/ps_bad.nii.gz"
python3 check_output.py message "Reference image must be" "$trekker" prepSuperpeaks --inp_surface "$out_dir/inputs/fs/surf/lh.white" --inp_ref_image "$out_dir/ps_dist.nii.gz" --inp_labels "$out_dir/inputs/fs/label/lh.cortex.label" --out_labels "$out_dir/ps_bad.nii.gz"
python3 check_output.py message "Requires either Freesurfer directory" "$trekker" prepSuperpeaks --inp_surface "$out_dir/inputs/fs/surf/lh.white" --out_labels "$out_dir/ps_bad.nii.gz"
python3 check_output.py missing "$out_dir/ps_bad.nii.gz"


echo
echo
echo "=========="
echo "===Test 63: prepHarp with missing Freesurfer files"
echo "=========="
echo
echo "--- aparc+aseg.mgz is missing ---"
python3 check_output.py message "aparc+aseg.mgz was not found" "$trekker" prepHarp "$out_dir/inputs" "$out_dir/ph_missing.vtk"
echo "--- Cortical surfaces are missing ---"
python3 check_output.py message "lh.pial was not found" "$trekker" prepHarp "$out_dir/inputs/fs" "$out_dir/ph_missing.vtk"
python3 check_output.py message "rh.aparc.annot was not found" "$trekker" prepHarp "$out_dir/inputs/fs" "$out_dir/ph_missing.vtk"
echo "--- Nothing is written ---"
python3 check_output.py missing "$out_dir/ph_missing.vtk"

echo
echo
echo "=========="
echo "===Test 64: track with superpeaks"
echo "=========="
echo
echo "--- Superpeaks are along the x axis, and only they are used ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/sp_1.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superpeaks "$out_dir/inputs/superpeaks.nii.gz" --superbias "$out_dir/inputs/superbias.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/sp_1.tck" 450 500
python3 check_output.py span "$out_dir/sp_1.tck" x 30 46
python3 check_output.py span "$out_dir/sp_1.tck" y 0 8
python3 check_output.py span "$out_dir/sp_1.tck" z 0 8
echo "--- Superpeaks are not used when the bias is 0 ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/sp_0.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superpeaks "$out_dir/inputs/superpeaks.nii.gz" --superbias "$out_dir/inputs/superbias_0.nii.gz"
python3 check_output.py span "$out_dir/sp_0.tck" y 10 42
echo "--- Superpeaks are not used where the bias is NaN ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/sp_nan.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superpeaks "$out_dir/inputs/superpeaks.nii.gz" --superbias "$out_dir/inputs/superbias_nan.nii.gz"
python3 check_output.py span "$out_dir/sp_nan.tck" y 10 42
echo "--- Errors ---"
python3 check_output.py message "--superpeaks requires" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/sp_bad.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superpeaks "$out_dir/inputs/superpeaks.nii.gz"
python3 check_output.py message "requires --superpeaks" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/sp_bad.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superbias "$out_dir/inputs/superbias.nii.gz"
python3 check_output.py missing "$out_dir/sp_bad.tck"

echo
echo
echo "=========="
echo "===Test 65: track with parameter images"
echo "=========="
echo
echo "--- Tracking stops where x is larger than 43 mm, since minDataSupport is 100 there ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_img.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport "$out_dir/inputs/param_100_half.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/pi_img.tck" 450 500
python3 check_output.py inside "$out_dir/pi_img.tck" x 10 43.5
echo "--- The same with an image that is NaN elsewhere, where the number is used ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_nan.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport "0.05,$out_dir/inputs/param_100_nan.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/pi_nan.tck" 450 500
python3 check_output.py inside "$out_dir/pi_nan.tck" x 10 43.5
python3 check_output.py json "$out_dir/pi_nan.json"
echo "--- Number is 100, and it is used where the image is NaN ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_nan100.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport "100,$out_dir/inputs/param_half_nan.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/pi_nan100.tck" 450 500
python3 check_output.py inside "$out_dir/pi_nan100.tck" x 10 43.5
echo "--- Number is also used outside of the image ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_small.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport "100,$out_dir/inputs/param_small.nii.gz"
python3 check_output.py inside "$out_dir/pi_small.tck" x 10 43.5
echo "--- Number is used everywhere, and it can have an exponent ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_num.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport 5e-2
python3 check_output.py inside "$out_dir/pi_num.tck" x 10 60
python3 check_output.py span "$out_dir/pi_num.tck" x 16 42
echo "--- Image values that can not be used are replaced with the defaults ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_zero.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --stepSize "$out_dir/inputs/param_0.nii.gz" --writeStepSize "$out_dir/inputs/param_0.nii.gz" --minRadiusOfCurvature "$out_dir/inputs/param_0.nii.gz" --maxEstInterval "$out_dir/inputs/param_0.nii.gz" --initMaxEstTrials "$out_dir/inputs/param_0.nii.gz" --propMaxEstTrials "$out_dir/inputs/param_0.nii.gz" --maxSamplingPerStep "$out_dir/inputs/param_0.nii.gz" --probeLength "$out_dir/inputs/param_0.nii.gz" --probeQuality "$out_dir/inputs/param_0.nii.gz" --probeCount "$out_dir/inputs/param_0.nii.gz" --useLegacySampling
python3 check_output.py count "$trekker" "$out_dir/pi_zero.tck" 400 500
echo "--- Defaults are used where images are NaN ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_allnan.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --stepSize "$out_dir/inputs/param_nan.nii.gz" --writeStepSize "$out_dir/inputs/param_nan.nii.gz" --minRadiusOfCurvature "$out_dir/inputs/param_nan.nii.gz" --maxEstInterval "$out_dir/inputs/param_nan.nii.gz" --initMaxEstTrials "$out_dir/inputs/param_nan.nii.gz" --propMaxEstTrials "$out_dir/inputs/param_nan.nii.gz" --maxSamplingPerStep "$out_dir/inputs/param_nan.nii.gz" --probeLength "$out_dir/inputs/param_nan.nii.gz" --probeQuality "$out_dir/inputs/param_nan.nii.gz" --probeCount "$out_dir/inputs/param_nan.nii.gz" --useLegacySampling
python3 check_output.py count "$trekker" "$out_dir/pi_allnan.tck" 400 500
echo "--- Errors ---"
python3 check_output.py message "nor an existing image" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_bad.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --stepSize missing.nii.gz
python3 check_output.py message "before the comma is not an integer" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/pi_bad.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --probeCount "2.5,$out_dir/inputs/param_0.nii.gz"
python3 check_output.py missing "$out_dir/pi_bad.tck"

echo
echo
echo "=========="
echo "===Test 66: derivative index2surface and recon"
echo "=========="
echo
echo "--- Connectivity is (1/2pi)exp(-d*d/2)*0.6827, where d is the distance to the streamline. Its derivative at d=0.5 is -0.048 along y, and 0 along x ---"
python3 check_output.py runs "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_ns" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz"
python3 check_output.py voxel "$out_dir/der_ns_weighted-direct_dir-1.nii.gz" 5 5 5 0 -0.001 0.001
python3 check_output.py voxel "$out_dir/der_ns_weighted-direct_dir-2.nii.gz" 5 5 5 0 -0.050 -0.046
python3 check_output.py runs "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_fw" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --finiteDiff forward --step 0.01 --dirRange 2 2
python3 check_output.py voxel "$out_dir/der_fw_weighted-direct_dir-2.nii.gz" 5 5 5 0 -0.050 -0.046
python3 check_output.py missing "$out_dir/der_fw_weighted-direct_dir-1.nii.gz"
echo "--- The same with a surface that the streamline crosses once ---"
python3 check_output.py runs "$trekker" derivative index2surface "$out_dir/inputs/line.tck" "$out_dir/inputs/plane.vtk" "$out_dir/der_idx"
python3 check_output.py exists "$out_dir/der_idx_idx.bin" "$out_dir/der_idx_pos.bin"
python3 check_output.py runs "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_s1" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --surfIndex "$out_dir/der_idx" --split 1
python3 check_output.py voxel "$out_dir/der_s1_weighted-direct_dir-2.nii.gz" 5 5 5 0 -0.050 -0.046
python3 check_output.py voxel "$out_dir/der_s1_weighted-magnitude_dir-2.nii.gz" 5 5 5 0 0.046 0.050
python3 check_output.py voxel "$out_dir/der_s1_binary-direct_dir-2.nii.gz" 5 5 5 0 0 0
python3 check_output.py voxel "$out_dir/der_s1_binary-magnitude_dir-2.nii.gz" 5 5 5 0 0 0
python3 check_output.py close "$out_dir/der_s1_weighted-direct_dir-2.nii.gz" "$out_dir/der_ns_weighted-direct_dir-2.nii.gz" 0.0001
echo "--- Results do not depend on the number of splits, and there can be more splits than voxels ---"
python3 check_output.py runs "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_s100" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --surfIndex "$out_dir/der_idx"
python3 check_output.py close "$out_dir/der_s1_weighted-magnitude_dir-2.nii.gz" "$out_dir/der_s100_weighted-magnitude_dir-2.nii.gz" 0.0001
echo "--- Last splits are computed first, then the rest is completed ---"
python3 check_output.py runs "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_c" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --surfIndex "$out_dir/der_idx" --split 10 --splitRange 9 10 --dirRange 2 2
python3 check_output.py lines "$out_dir/der_c_binary-direct_dir-2_log" 2
python3 check_output.py runs "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_c" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --surfIndex "$out_dir/der_idx" --continue --dirRange 2 2
python3 check_output.py lines "$out_dir/der_c_binary-direct_dir-2_log" 10
python3 check_output.py close "$out_dir/der_s1_weighted-direct_dir-2.nii.gz" "$out_dir/der_c_weighted-direct_dir-2.nii.gz" 0.0001
python3 check_output.py close "$out_dir/der_s1_weighted-magnitude_dir-2.nii.gz" "$out_dir/der_c_weighted-magnitude_dir-2.nii.gz" 0.0001
echo "--- The streamline is in the voxel only before the shift with 2 mm steps ---"
python3 check_output.py runs "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_b" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --surfIndex "$out_dir/der_idx" --sumMode binary --step 2 --dirRange 2 2
python3 check_output.py voxel "$out_dir/der_b_binary-direct_dir-2.nii.gz" 5 5 5 0 -20 -5
python3 check_output.py voxel "$out_dir/der_b_binary-magnitude_dir-2.nii.gz" 5 5 5 0 5 20
echo "--- Only the voxels in the mask are computed ---"
python3 check_output.py runs "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_m" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --mask "$out_dir/inputs/der_mask.nii.gz" --dirRange 2 2
python3 check_output.py voxel "$out_dir/der_m_weighted-direct_dir-2.nii.gz" 5 5 5 0 -0.050 -0.046
python3 check_output.py voxel "$out_dir/der_m_weighted-direct_dir-2.nii.gz" 4 5 5 0 0 0
echo "--- Errors ---"
python3 check_output.py message "already exists" "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_ns" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz"
python3 check_output.py message "--surfIndex is required" "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_bad" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --sumMode all
python3 check_output.py message "does not exist" "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_bad" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --surfIndex missing
python3 check_output.py message "between 1 and 3" "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_bad" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --dirRange 2 4
python3 check_output.py message "between 1 and 5" "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_bad" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --surfIndex "$out_dir/der_idx" --split 5 --splitRange 4 6
python3 check_output.py message "Split count is 5" "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_c" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --surfIndex "$out_dir/der_idx" --continue --split 5 --dirRange 2 2
python3 check_output.py message "must have the same dimensions" "$trekker" derivative recon "$out_dir/inputs/line.tck" "$out_dir/der_bad" -d "$out_dir/inputs/directions.txt" --template "$out_dir/inputs/der_grid.nii.gz" --mask "$out_dir/inputs/der_mask_small.nii.gz"
python3 check_output.py missing "$out_dir/der_bad_weighted-direct_dir-1.nii.gz"

echo
echo
echo "=========="
echo "===Test 67: derivative proc"
echo "=========="
echo
echo "--- Derivatives are 1, -2 and 3 in all 8 voxels ---"
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_max.nii.gz" --mode max
python3 check_output.py sum "$out_dir/dp_max.nii.gz" 23.99 24.01
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_min.nii.gz" --mode min
python3 check_output.py sum "$out_dir/dp_min.nii.gz" 7.99 8.01
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_meanAbs.nii.gz" --mode meanAbs
python3 check_output.py sum "$out_dir/dp_meanAbs.nii.gz" 15.99 16.01
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_std.nii.gz" --mode std
python3 check_output.py sum "$out_dir/dp_std.nii.gz" 6.52 6.54
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_DEC_max.nii.gz" --mode DEC_max --dir "$out_dir/inputs/directions.txt"
python3 check_output.py voxel "$out_dir/dp_DEC_max.nii.gz" 1 1 1 0 0 0
python3 check_output.py voxel "$out_dir/dp_DEC_max.nii.gz" 1 1 1 1 0 0
python3 check_output.py voxel "$out_dir/dp_DEC_max.nii.gz" 1 1 1 2 2.99 3.01
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_DEC_min.nii.gz" --mode DEC_min --dir "$out_dir/inputs/directions.txt"
python3 check_output.py voxel "$out_dir/dp_DEC_min.nii.gz" 1 1 1 0 0.99 1.01
python3 check_output.py voxel "$out_dir/dp_DEC_min.nii.gz" 1 1 1 1 0 0
python3 check_output.py voxel "$out_dir/dp_DEC_min.nii.gz" 1 1 1 2 0 0
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_DEC_meanAbs.nii.gz" --mode DEC_meanAbs --dir "$out_dir/inputs/directions.txt"
python3 check_output.py voxel "$out_dir/dp_DEC_meanAbs.nii.gz" 1 1 1 0 0.33 0.34
python3 check_output.py voxel "$out_dir/dp_DEC_meanAbs.nii.gz" 1 1 1 1 0.66 0.67
python3 check_output.py voxel "$out_dir/dp_DEC_meanAbs.nii.gz" 1 1 1 2 0.99 1.01
echo "--- First coefficient is (1-1/3)^2 + (1-2/3)^2 + 0, times 0.2821 ---"
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_SF.nii.gz" --mode SF --power 2 --dir "$out_dir/inputs/directions.txt"
python3 check_output.py voxel "$out_dir/dp_SF.nii.gz" 1 1 1 0 0.156 0.158
echo "--- Images with zeros ---"
python3 check_output.py runs "$trekker" derivative proc "$out_dir/inputs/derivatives_0.nii.gz" "$out_dir/dp_0.nii.gz" --mode SF --dir "$out_dir/inputs/directions.txt"
python3 check_output.py sum "$out_dir/dp_0.nii.gz" 0
echo "--- Outputs of recon are read using their prefix ---"
python3 check_output.py runs "$trekker" derivative proc "$out_dir/der_s1_weighted-magnitude" "$out_dir/dp_pre.nii.gz" --mode max
python3 check_output.py voxel "$out_dir/dp_pre.nii.gz" 5 5 5 0 0.046 0.050
echo "--- Errors ---"
python3 check_output.py message "--dir is required" "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_bad.nii.gz" --mode DEC_max
python3 check_output.py message "Unknown --mode" "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_bad.nii.gz" --mode sum
python3 check_output.py message "does not exist" "$trekker" derivative proc "$out_dir/der_c_weighted-direct" "$out_dir/dp_bad.nii.gz" --mode max
python3 check_output.py message "does not match the number" "$trekker" derivative proc "$out_dir/inputs/derivatives.nii.gz" "$out_dir/dp_bad.nii.gz" --mode DEC_max --dir "$out_dir/inputs/directions_2.txt"
python3 check_output.py missing "$out_dir/dp_bad.nii.gz"

echo
echo
echo "=========="
echo "===Test 68: groups and integer fields of trx files"
echo "=========="
echo
echo "--- Groups are kept by select, and they only have the selected streamlines ---"
python3 check_output.py runs "$trekker" select "$out_dir/inputs/groups.trx" "$out_dir/trx_sel.trx" --ordered 0 2
python3 check_output.py count "$trekker" "$out_dir/trx_sel.trx" 2
python3 check_output.py field "$trekker" "$out_dir/trx_sel.trx" firstTwo
python3 check_output.py nofield "$trekker" "$out_dir/trx_sel.trx" onlyLast
echo "--- Integer fields and groups are kept by fieldImport, and large values are exact ---"
cp "$out_dir/inputs/groups.trx" "$out_dir/trx_ids.trx"
python3 check_output.py runs "$trekker" fieldImport "$out_dir/trx_ids.trx" "$out_dir/inputs/trx_ids.txt" STREAMLINE int 1 id --isASCII
python3 check_output.py field "$trekker" "$out_dir/trx_ids.trx" id
python3 check_output.py field "$trekker" "$out_dir/trx_ids.trx" firstTwo
python3 check_output.py field "$trekker" "$out_dir/trx_ids.trx" onlyLast
python3 check_output.py runs "$trekker" fieldExport "$out_dir/trx_ids.trx" "$out_dir/trx_ids.csv" --fields id --skipFieldNames
python3 check_output.py contains "$out_dir/trx_ids.csv" 100001.000000
echo "--- Empty streamlines are not written, and the others keep their own values: 10, 12 and 13 ---"
python3 check_output.py runs "$trekker" select "$out_dir/inputs/empty_streamline.trx" "$out_dir/trx_values.trx" --ordered 1 4
python3 check_output.py count "$trekker" "$out_dir/trx_values.trx" 3
python3 check_output.py runs "$trekker" fieldExport "$out_dir/trx_values.trx" "$out_dir/trx_values.csv" --fields value --skipFieldNames
python3 check_output.py contains "$out_dir/trx_values.csv" 13.000000

echo
echo
echo "=========="
echo "===Test 69: filter when there is no valid seed"
echo "=========="
echo
echo "--- Seeds are always rejected. The number of trials is limited, so filtering has to finish ---"
python3 check_output.py runs "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/noSeed_one.vtk" --seed "$test_data_dir/L_LGN.nii.gz" --discard_seed "$test_data_dir/L_LGN.nii.gz" --seed_trials 5 --oneSided
python3 check_output.py count "$trekker" "$out_dir/noSeed_one.vtk" 0
python3 check_output.py runs "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/noSeed_two.vtk" --seed "$test_data_dir/L_LGN.nii.gz" --discard_seed "$test_data_dir/L_LGN.nii.gz" --seed_trials 5
python3 check_output.py count "$trekker" "$out_dir/noSeed_two.vtk" 0

echo
echo
echo "=========="
echo "===Test 70: thickness of superficial white matter"
echo "=========="
echo
echo "--- Labels depend on the minimum thickness. The sum is the same as in Test 62 if the option is not used ---"
python3 check_output.py runs "$trekker" prepSuperpeaks "$out_dir/inputs/fs" --minSup 5 --out_labels "$out_dir/ps_min5.nii.gz"
python3 check_output.py sum "$out_dir/ps_min5.nii.gz" 62000 63200

echo
echo
echo "=========="
echo "===Test 71: image crop and pad"
echo "=========="
echo
echo "--- Second voxel of the cropped image was at 3,1,0. Padding puts back the number of slices that were removed. ---"
python3 check_output.py runs "$trekker" image crop "$out_dir/inputs/img_u8.nii.gz" "$out_dir/img_crop.nii.gz" -i 3 8 -j 2 5
python3 check_output.py voxel "$out_dir/img_crop.nii.gz" 1 0 0 0 14 14
python3 check_output.py voxel "$out_dir/img_crop.nii.gz" 5 3 5 0 48 48
python3 check_output.py runs "$trekker" image pad "$out_dir/img_crop.nii.gz" "$out_dir/img_pad.nii.gz" -i 2 2 -j 1 3 -p 7
python3 check_output.py voxel "$out_dir/img_pad.nii.gz" 3 1 0 0 14 14
python3 check_output.py voxel "$out_dir/img_pad.nii.gz" 0 0 0 0 7 7
python3 check_output.py voxel "$out_dir/img_pad.nii.gz" 9 7 5 0 7 7
python3 check_output.py runs "$trekker" image pad "$out_dir/inputs/img_x.nii.gz" "$out_dir/img_pad_float.nii.gz" -k 1 0 -p -2.5
python3 check_output.py voxel "$out_dir/img_pad_float.nii.gz" 5 5 0 0 -2.5 -2.5
python3 check_output.py voxel "$out_dir/img_pad_float.nii.gz" 5 5 1 0 10 10
python3 check_output.py runs "$trekker" image pad "$out_dir/inputs/img_u8.nii.gz" "$out_dir/img_pad_same.nii.gz" -i 2 1
python3 check_output.py runs "$trekker" image crop "$out_dir/img_pad_same.nii.gz" "$out_dir/img_same.nii.gz" -i 3 12
python3 check_output.py close "$out_dir/img_same.nii.gz" "$out_dir/inputs/img_u8.nii.gz" 0
python3 check_output.py fails "$trekker" image crop "$out_dir/inputs/img_u8.nii.gz" "$out_dir/img_wrong.nii.gz" -i 3 11
python3 check_output.py fails "$trekker" image crop "$out_dir/inputs/img_u8.nii.gz" "$out_dir/img_wrong.nii.gz" -i 5 4
python3 check_output.py fails "$trekker" image pad "$out_dir/inputs/img_u8.nii.gz" "$out_dir/img_wrong.nii.gz" -i -1 0
python3 check_output.py message "already exists" "$trekker" image crop "$out_dir/inputs/img_u8.nii.gz" "$out_dir/img_crop.nii.gz" -i 3 8
python3 check_output.py missing "$out_dir/img_wrong.nii.gz"
echo
echo
echo "=========="
echo "===Test 72: image math"
echo "=========="
echo
echo "--- Values of integer images are limited to the range of the datatype ---"
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" add 100 -o "$out_dir/math_add.nii.gz"
python3 check_output.py voxel "$out_dir/math_add.nii.gz" 9 0 0 0 110 110
python3 check_output.py voxel "$out_dir/math_add.nii.gz" 9 3 2 0 255 255
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" sub "$out_dir/inputs/img_u8.nii.gz" -o "$out_dir/math_sub.nii.gz"
python3 check_output.py sum "$out_dir/math_sub.nii.gz" 0 0
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" div 0 -o "$out_dir/math_div.nii.gz"
python3 check_output.py sum "$out_dir/math_div.nii.gz" 122400 122400
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" rescaleToRange 0 100 -o "$out_dir/math_rescale.nii.gz"
python3 check_output.py voxel "$out_dir/math_rescale.nii.gz" 0 0 0 0 0 0
python3 check_output.py voxel "$out_dir/math_rescale.nii.gz" 0 2 1 0 50 50
python3 check_output.py voxel "$out_dir/math_rescale.nii.gz" 9 3 2 0 100 100
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" sqrt -o "$out_dir/math_sqrt.nii.gz"
python3 check_output.py voxel "$out_dir/math_sqrt.nii.gz" 1 0 0 0 1.4142 1.4143
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/img_ball.nii.gz" thresh 0 100 -o "$out_dir/math_thresh.nii.gz" -d UINT8
python3 check_output.py sum "$out_dir/math_thresh.nii.gz" 450 600
python3 check_output.py runs "$trekker" image math "$out_dir/math_thresh.nii.gz" erode -o "$out_dir/math_erode.nii.gz"
python3 check_output.py sum "$out_dir/math_erode.nii.gz" 200 400
python3 check_output.py runs "$trekker" image math "$out_dir/math_thresh.nii.gz" conn -o "$out_dir/math_conn.nii.gz"
python3 check_output.py close "$out_dir/math_conn.nii.gz" "$out_dir/math_thresh.nii.gz" 0
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" stats_min_max
python3 check_output.py fails "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" add "$out_dir/inputs/img_x.nii.gz" -o "$out_dir/math_wrong.nii.gz"
python3 check_output.py fails "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" unknown -o "$out_dir/math_wrong.nii.gz"
python3 check_output.py fails "$trekker" image math "$out_dir/inputs/img_u8.nii.gz" clamp 1 -o "$out_dir/math_wrong.nii.gz"
python3 check_output.py missing "$out_dir/math_wrong.nii.gz"
echo
echo
echo "=========="
echo "===Test 73: image resample"
echo "=========="
echo
echo "--- Each voxel of the input has its own x coordinate. So, the values must be the x coordinates in the output too. ---"
python3 check_output.py runs "$trekker" image resample "$out_dir/inputs/img_x.nii.gz" "$out_dir/resample_bbox.nii.gz" --bbox 10 20 10 20 10 20 1
python3 check_output.py voxel "$out_dir/resample_bbox.nii.gz" 0 5 5 0 10.499 10.501
python3 check_output.py voxel "$out_dir/resample_bbox.nii.gz" 9 5 5 0 19.499 19.501
python3 check_output.py runs "$trekker" image resample "$out_dir/inputs/img_x.nii.gz" "$out_dir/resample_template.nii.gz" --template "$out_dir/resample_bbox.nii.gz"
python3 check_output.py close "$out_dir/resample_template.nii.gz" "$out_dir/resample_bbox.nii.gz" 0.0001
echo
echo "--- Values must also be the same on the last slices with linear interpolation ---"
python3 check_output.py runs "$trekker" image resample "$out_dir/inputs/img_x.nii.gz" "$out_dir/resample_last.nii.gz" --voxDim 2
python3 check_output.py close "$out_dir/resample_last.nii.gz" "$out_dir/inputs/img_x.nii.gz" 0.0001
python3 check_output.py runs "$trekker" image resample "$out_dir/inputs/img_u8.nii.gz" "$out_dir/resample_same.nii.gz" --voxDim 2 --interp NEAREST
python3 check_output.py close "$out_dir/resample_same.nii.gz" "$out_dir/inputs/img_u8.nii.gz" 0
python3 check_output.py runs "$trekker" image resample "$out_dir/inputs/img_u8.nii.gz" "$out_dir/resample_double.nii.gz" --voxDim 1 --interp NEAREST
python3 check_output.py sum "$out_dir/resample_double.nii.gz" 347520 347520
python3 check_output.py fails "$trekker" image resample "$out_dir/inputs/img_x.nii.gz" "$out_dir/resample_wrong.nii.gz" --voxDim 0
python3 check_output.py fails "$trekker" image resample "$out_dir/inputs/img_x.nii.gz" "$out_dir/resample_wrong.nii.gz" --bbox 20 10 10 20 10 20
python3 check_output.py missing "$out_dir/resample_wrong.nii.gz"
echo
echo
echo "=========="
echo "===Test 74: image sf2sh and sh2sf"
echo "=========="
echo
echo "--- Coefficients must be the same after they are converted to a spherical function and back ---"
python3 check_output.py runs "$trekker" image sf2sh "$out_dir/inputs/img_sf.nii.gz" "$out_dir/inputs/sf_directions.txt" "$out_dir/sh.nii.gz" -o 4 --ignoreOddCoefs
python3 check_output.py runs "$trekker" image sh2sf "$out_dir/sh.nii.gz" "$out_dir/inputs/sf_directions.txt" "$out_dir/sf.nii.gz"
python3 check_output.py runs "$trekker" image sf2sh "$out_dir/sf.nii.gz" "$out_dir/inputs/sf_directions.txt" "$out_dir/sh_again.nii.gz" -o 4 --ignoreOddCoefs
python3 check_output.py close "$out_dir/sh_again.nii.gz" "$out_dir/sh.nii.gz" 0.15
echo
echo "--- Smoothing must not depend on the lengths of the directions ---"
python3 check_output.py runs "$trekker" image sf2sh "$out_dir/inputs/img_sf.nii.gz" "$out_dir/inputs/sf_directions.txt" "$out_dir/sh_smooth.nii.gz" -o 4 --ignoreOddCoefs --smoothing 25
python3 check_output.py runs "$trekker" image sf2sh "$out_dir/inputs/img_sf.nii.gz" "$out_dir/inputs/sf_directions_scaled.txt" "$out_dir/sh_smooth_scaled.nii.gz" -o 4 --ignoreOddCoefs --smoothing 25
python3 check_output.py close "$out_dir/sh_smooth_scaled.nii.gz" "$out_dir/sh_smooth.nii.gz" 0.0001
python3 check_output.py fails "$trekker" image sf2sh "$out_dir/inputs/img_ball.nii.gz" "$out_dir/inputs/sf_directions.txt" "$out_dir/sh_wrong.nii.gz"
python3 check_output.py fails "$trekker" image sf2sh "$out_dir/inputs/img_sf.nii.gz" "$out_dir/inputs/transform.txt" "$out_dir/sh_wrong.nii.gz"
python3 check_output.py missing "$out_dir/sh_wrong.nii.gz"
echo
echo
echo "=========="
echo "===Test 75: image isosurface and map2surf"
echo "=========="
echo
echo "--- Radius of the ball is 10 mm, i.e., its volume is 4189 mm3 ---"
python3 check_output.py runs "$trekker" image isosurface "$out_dir/inputs/img_ball.nii.gz" "$out_dir/iso.vtk" --isovalue 0
python3 check_output.py volume "$trekker" "$out_dir/iso.vtk" 4000 4200
python3 check_output.py runs "$trekker" image isosurface "$out_dir/math_thresh.nii.gz" "$out_dir/iso_label.vtk" --label 1
python3 check_output.py volume "$trekker" "$out_dir/iso_label.vtk" 3600 4800
python3 check_output.py runs "$trekker" image map2surf "$out_dir/inputs/img_7.nii.gz" "$out_dir/iso.vtk" "$out_dir/map2surf.vtk" seven
python3 check_output.py runs "$trekker" fieldExport "$out_dir/map2surf.vtk" "$out_dir/map2surf.csv" --fields seven
python3 check_output.py contains "$out_dir/map2surf.csv" 7.0000
echo
echo "--- Vertices must not become NAN if there are faces with zero area ---"
python3 check_output.py runs "$trekker" image isosurface "$out_dir/inputs/img_lattice_ball.nii.gz" "$out_dir/iso_lattice.vtk" --isovalue 0
python3 check_output.py runs "$trekker" image map2surf "$out_dir/inputs/img_7.nii.gz" "$out_dir/iso_lattice.vtk" "$out_dir/map2surf_inflated.vtk" seven --inflate 2
python3 check_output.py bounds "$trekker" "$out_dir/map2surf_inflated.vtk" 8 32 8 32 8 32
python3 check_output.py fails "$trekker" image isosurface "$out_dir/inputs/img_ball.nii.gz" "$out_dir/iso_wrong.vtk"
python3 check_output.py fails "$trekker" image map2surf "$out_dir/inputs/img_7.nii.gz" "$out_dir/map2surf.vtk" "$out_dir/iso_wrong.vtk" seven
python3 check_output.py missing "$out_dir/iso_wrong.vtk"
echo
echo
echo "=========="
echo "===Test 76: converting images"
echo "=========="
echo
echo "--- Values must be the same after the image is converted to .mgz and back ---"
python3 check_output.py runs "$trekker" convert "$out_dir/inputs/img_u8.nii.gz" "$out_dir/convert.mgz"
python3 check_output.py runs "$trekker" convert "$out_dir/convert.mgz" "$out_dir/convert_back.nii.gz"
python3 check_output.py close "$out_dir/convert_back.nii.gz" "$out_dir/inputs/img_u8.nii.gz" 0
python3 check_output.py runs "$trekker" info "$out_dir/convert.mgz"
python3 check_output.py fails "$trekker" convert "$out_dir/inputs/img_u8.nii.gz" "$out_dir/convert_wrong.vtk"
python3 check_output.py fails "$trekker" convert "$out_dir/inputs/img_u8.nii.gz" "$out_dir/convert_wrong.nii.gz" --ascii
python3 check_output.py missing "$out_dir/convert_wrong.vtk"
python3 check_output.py missing "$out_dir/convert_wrong.nii.gz"
echo
echo
echo "=========="
echo "===Test 77: superbias, and parameters that change with it"
echo "=========="
echo
echo "--- Superbias is between 0 and 1 in superficial white matter, and NaN elsewhere ---"
python3 check_output.py runs "$trekker" prepSuperpeaks "$out_dir/inputs/fs" --out_superpeaks "$out_dir/tp_superpeaks.nii.gz" --out_superbias "$out_dir/tp_superbias.nii.gz"
python3 check_output.py voxel "$out_dir/tp_superbias.nii.gz" 48 20 32 0 nan nan
python3 check_output.py voxel "$out_dir/tp_superbias.nii.gz" 48 19 32 0 0.50 0.60
python3 check_output.py voxel "$out_dir/tp_superbias.nii.gz" 48 18 32 0 0.99 1.00
python3 check_output.py voxel "$out_dir/tp_superbias.nii.gz" 48 17 32 0 nan nan
echo "--- Streamlines pass through deep white matter, where tracking is as usual. FOD is not mixed up with the values of the parameter before it ---"
python3 check_output.py runs "$trekker" track --minDataSupport 0.001 0.01 --minRadiusOfCurvature 0.1 0.5 --stepSize 0.005 0.025 --writeStepSize 0.1 0.5 --probeLength 0.05 0.25 "$test_data_dir/FOD.nii.gz" -o "$out_dir/tp_through.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/tp_superpeaks.nii.gz" --superbias "$out_dir/tp_superbias.nii.gz"
python3 check_output.py span "$out_dir/tp_through.tck" z 10 110
echo "--- Streamlines stop at deep white matter if the first of the three values, which is used where superbias is NaN, is 100 ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/tp.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/tp_superpeaks.nii.gz" --superbias "$out_dir/tp_superbias.nii.gz" --minDataSupport 100 0.001 0.01 --minRadiusOfCurvature 0.1 0.5 --stepSize 0.005 0.025 --writeStepSize 0.1 0.5 --probeLength 0.05 0.25 --probeCount 2 6 --probeRadius 0 0.05
python3 check_output.py count "$trekker" "$out_dir/tp.tck" 100 200
python3 check_output.py inside "$out_dir/tp.tck" z 8 16
python3 check_output.py json "$out_dir/tp.json"
python3 check_output.py contains "$out_dir/tp.json" "0.001,0.01"
echo "--- Superbias can be used as the seed image ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/tp_seed.tck" --seed "$out_dir/tp_superbias.nii.gz" --seed_count 100 --maxlength 50 --superpeaks "$out_dir/tp_superpeaks.nii.gz" --superbias "$out_dir/tp_superbias.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/tp_seed.tck" 50 100
echo "--- Errors ---"
python3 check_output.py message "require --superpeaks" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/tp_bad.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --minDataSupport 0.001 0.01
python3 check_output.py message "At most three numbers" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/tp_bad.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/tp_superpeaks.nii.gz" --superbias "$out_dir/tp_superbias.nii.gz" --minDataSupport 1 2 3 4
python3 check_output.py message "must be integers" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/tp_bad.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/tp_superpeaks.nii.gz" --superbias "$out_dir/tp_superbias.nii.gz" --probeCount 1.5 4
python3 check_output.py message "is too small" "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/tp_bad.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/tp_superpeaks.nii.gz" --superbias "$out_dir/tp_superbias.nii.gz" --stepSize 0 0.1
python3 check_output.py missing "$out_dir/tp_bad.tck"
echo
echo
echo "=========="
echo "===Test 78: directions of glued faces, and very short superpeaks"
echo "=========="
echo
echo "--- Glued surface does not have flipped faces, which look like holes ---"
python3 check_output.py holes "$trekker" "$out_dir/ms_glue.vtk" 0
echo "--- Superpeaks are used even when they are very short ---"
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/superpeaks.nii.gz" mult 1e-10 -o "$out_dir/tp_short.nii.gz"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" -o "$out_dir/tp_short.tck" --seed 35,25,24,2 --seed_count 200 --maxlength 20 --stopAtMax --superpeaks "$out_dir/tp_short.nii.gz" --superbias "$out_dir/inputs/superbias.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/tp_short.tck" 100 200
echo
echo
echo "=========="
echo "===Test 79: prepSuperpeaks --extendToGM"
echo "=========="
echo
echo "--- Superpeaks continue through gray matter, where superbias is 1 and label is 7. White matter does not change ---"
python3 check_output.py runs "$trekker" prepSuperpeaks "$out_dir/inputs/fs_pial" --extendToGM --out_labels "$out_dir/gm_labels.nii.gz" --out_superpeaks "$out_dir/gm_superpeaks.nii.gz" --out_superbias "$out_dir/gm_superbias.nii.gz"
python3 check_output.py voxel "$out_dir/gm_labels.nii.gz" 48 16 32 0 7 7
python3 check_output.py voxel "$out_dir/gm_labels.nii.gz" 48 14 32 0 0 0
python3 check_output.py voxel "$out_dir/gm_labels.nii.gz" 16 16 32 0 7 7
python3 check_output.py voxel "$out_dir/gm_superbias.nii.gz" 48 16 32 0 1 1
python3 check_output.py voxel "$out_dir/gm_superbias.nii.gz" 48 14 32 0 nan nan
python3 check_output.py voxel "$out_dir/gm_superbias.nii.gz" 48 19 32 0 0.50 0.60
python3 check_output.py voxel "$out_dir/gm_superpeaks.nii.gz" 48 16 32 2 0.01 1
python3 check_output.py voxel "$out_dir/gm_superpeaks.nii.gz" 48 16 32 0 -0.01 0.01
echo "--- There is no gray matter on the side that faces the other hemisphere ---"
python3 check_output.py voxel "$out_dir/gm_labels.nii.gz" 33 32 32 0 0 0
echo "--- Single surface ---"
python3 check_output.py runs "$trekker" prepSuperpeaks --extendToGM --inp_surface "$out_dir/inputs/fs_pial/surf/lh.white" --inp_pial "$out_dir/inputs/fs_pial/surf/lh.pial" --inp_ref_image "$out_dir/inputs/fs_pial/mri/orig.mgz" --inp_labels "$out_dir/inputs/fs_pial/label/lh.cortex.label" --out_labels "$out_dir/gm_lh_labels.nii.gz"
python3 check_output.py voxel "$out_dir/gm_lh_labels.nii.gz" 48 16 32 0 7 7
python3 check_output.py voxel "$out_dir/gm_lh_labels.nii.gz" 16 16 32 0 0 0
echo "--- Errors ---"
python3 check_output.py message "Required file not found" "$trekker" prepSuperpeaks "$out_dir/inputs/fs" --extendToGM --out_labels "$out_dir/gm_bad.nii.gz"
python3 check_output.py message "requires --inp_pial" "$trekker" prepSuperpeaks --extendToGM --inp_surface "$out_dir/inputs/fs_pial/surf/lh.white" --inp_ref_image "$out_dir/inputs/fs_pial/mri/orig.mgz" --inp_labels "$out_dir/inputs/fs_pial/label/lh.cortex.label" --out_labels "$out_dir/gm_bad.nii.gz"
python3 check_output.py message "requires at least one of" "$trekker" prepSuperpeaks "$out_dir/inputs/fs_pial" --extendToGM --out_dist "$out_dir/gm_bad.nii.gz"
python3 check_output.py missing "$out_dir/gm_bad.nii.gz"
echo
echo
echo "=========="
echo "===Test 80: harp"
echo "=========="
echo
echo "--- Expected labels and counts ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_L2.vtk" "$out_dir/harp.int64" --out_coarse_labels "$out_dir/harp_coarse.int32" --out_counts "$out_dir/harp.csv"
python3 check_output.py same "$out_dir/harp.int64" "$out_dir/inputs/harp_labels.int64"
python3 check_output.py same "$out_dir/harp_coarse.int32" "$out_dir/inputs/harp_coarse.int32"
python3 check_output.py contains "$out_dir/harp.csv" "-13,0,trj10,1"
python3 check_output.py contains "$out_dir/harp.csv" "Total number of analyzed streamlines,11"
python3 check_output.py contains "$out_dir/harp.csv" "L1 implausible,3"
python3 check_output.py contains "$out_dir/harp.csv" "L1 plausible,8"
python3 check_output.py contains "$out_dir/harp.csv" "L2 implausible,3"
python3 check_output.py contains "$out_dir/harp.csv" "L2 plausible,5"
python3 check_output.py contains "$out_dir/harp.csv" "-2,-3,CSF+END,1"
python3 check_output.py contains "$out_dir/harp.csv" "4,203,CER_GM___BS,1"
python3 check_output.py contains "$out_dir/harp.csv" ",Breaks rule 3 (END),2"
echo "--- Labels can be used with the select command ---"
python3 check_output.py runs "$trekker" select "$out_dir/inputs/harp.tck" "$out_dir/harp_sel.tck" --label "$out_dir/harp.int64,-4,0,201,201,-3,-2"
python3 check_output.py count "$trekker" "$out_dir/harp_sel.tck" 3
python3 check_output.py runs "$trekker" select "$out_dir/inputs/harp.tck" "$out_dir/harp_sel2.tck" --label "$out_dir/harp_coarse.int32,2"
python3 check_output.py count "$trekker" "$out_dir/harp_sel2.tck" 5
python3 check_output.py message "Label file size does not match" "$trekker" select "$out_dir/inputs/harp.tck" "$out_dir/harp_bad.tck" --label "$out_dir/inputs/labels.uint16,3"
python3 check_output.py message "Each label in this file has two numbers" "$trekker" select "$out_dir/inputs/harp.tck" "$out_dir/harp_bad.tck" --label "$out_dir/harp.int64,4"
echo "--- Left subcortex has an abnormality, and right subcortex is missing. The streamline between them is still plausible ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_L2_abn.vtk" "$out_dir/harp_abn.int64" --out_counts "$out_dir/harp_abn.csv"
python3 check_output.py contains "$out_dir/harp_abn.csv" "7,99999,ABN___UNKNOWN,1"
python3 check_output.py contains "$out_dir/harp_abn.csv" ",L2 plausible,5"
echo "--- Streamlines can end in the background ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_L2_bg.vtk" "$out_dir/harp_bg.int64" --out_counts "$out_dir/harp_bg.csv"
python3 check_output.py contains "$out_dir/harp_bg.csv" "1,7,ABN___BG,1"
python3 check_output.py contains "$out_dir/harp_bg.csv" ",L2 plausible,5"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2_bg.vtk" -o "$out_dir/harp_cranial.tck" --cranial
python3 check_output.py count "$trekker" "$out_dir/harp_cranial.tck" 1 2
echo "--- Streamlines that are never in the brain are implausible ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp_mask.tck" "$out_dir/inputs/harp_L2_bg.vtk" "$out_dir/harp_mask.int64"
python3 check_output.py same "$out_dir/harp_mask.int64" "$out_dir/inputs/harp_mask.int64"
echo "--- Surface without the harp field ---"
python3 check_output.py message "must have an integer field" "$trekker" harp "$out_dir/inputs/harp.tck" "$test_data_dir/L_LGN.vtk" "$out_dir/harp_bad.int64"
python3 check_output.py missing "$out_dir/harp_bad.int64"
echo
echo
echo "=========="
echo "===Test 81: filter --harp"
echo "=========="
echo
echo "--- Three streamlines can be cropped to end in the regions, with HARP labels 30100302, 400004 and -13. The last one is implausible ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_keepall.tck" --harp_keep all
python3 check_output.py count "$trekker" "$out_dir/fh_keepall.tck" 3
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_harp.tck" --saveDiscarded "$out_dir/fh_disc.tck"
python3 check_output.py count "$trekker" "$out_dir/fh_harp.tck" 2
python3 check_output.py count "$trekker" "$out_dir/fh_disc.tck" 9
echo "--- The report has the HARP rules, also for the streamlines that are discarded by the pathway rules of HARP ---"
python3 check_output.py prints "rule 3 (END)" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_report.tck" --force
python3 check_output.py prints "rule 13 (trj10)" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_report.tck" --force
echo "--- All the remaining streamlines are plausible ---"
python3 check_output.py runs "$trekker" harp "$out_dir/fh_harp.tck" "$out_dir/inputs/harp_L2.vtk" "$out_dir/fh_harp.int64" --out_counts "$out_dir/fh_harp.csv"
python3 check_output.py contains "$out_dir/fh_harp.csv" "L2 plausible,2"
echo "--- Selected connections and rules ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_trj10.tck" --harp_keep trj10
python3 check_output.py count "$trekker" "$out_dir/fh_trj10.tck" 1
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_sub_trj10.tck" --harp_keep SUB-SUB,trj10
python3 check_output.py count "$trekker" "$out_dir/fh_sub_trj10.tck" 2
echo "--- Maximum number of streamlines is for those that are kept by HARP ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_max.tck" --maxOut 1
python3 check_output.py count "$trekker" "$out_dir/fh_max.tck" 1
echo "--- Six streamlines can be cropped to end in the regions, and three of them are implausible at level 2 ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp_shifted.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_L2s.tck"
python3 check_output.py count "$trekker" "$out_dir/fh_L2s.tck" 3
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp_shifted.tck" --harp "$out_dir/inputs/harp_L2.nii.gz" -o "$out_dir/fh_L2i.tck"
python3 check_output.py count "$trekker" "$out_dir/fh_L2i.tck" 3
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp_shifted.tck" --harp "$out_dir/inputs/harp_L1.vtk" -o "$out_dir/fh_L1s.tck"
python3 check_output.py count "$trekker" "$out_dir/fh_L1s.tck" 6
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp_shifted.tck" --harp "$out_dir/inputs/harp_L1.nii.gz" -o "$out_dir/fh_L1i.tck"
python3 check_output.py count "$trekker" "$out_dir/fh_L1i.tck" 6
python3 check_output.py runs "$trekker" harp "$out_dir/fh_L2i.tck" "$out_dir/inputs/harp_L2.nii.gz" "$out_dir/fh_L2i.int64" --out_counts "$out_dir/fh_L2i.csv"
python3 check_output.py contains "$out_dir/fh_L2i.csv" "L2 plausible,3"
echo "--- Seeds are allowed in all regions ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2_bg.vtk" -o "$out_dir/fh_all.tck" --intracortical --cranial
echo "--- Errors ---"
python3 check_output.py message "requires --harp" "$trekker" filter "$out_dir/inputs/harp.tck" -o "$out_dir/fh_bad.tck" --harp_keep trj1
python3 check_output.py message "Unknown HARP class" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_bad.tck" --harp_keep LN_GM-LN_GM,trj99
python3 check_output.py message "Invalid sphere" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_bad.tck" -p discard_if_enters 1,2,x,4
python3 check_output.py message "It must be created with prepHarp" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_otherField.vtk" -o "$out_dir/fh_bad.tck"
python3 check_output.py message "cannot be used together" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" --seed 0,0,0,5 -o "$out_dir/fh_bad.tck"
python3 check_output.py message "requires --harp" "$trekker" filter "$out_dir/inputs/harp.tck" -o "$out_dir/fh_bad.tck" --cranial
python3 check_output.py message "does not have this region: BG" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.nii.gz" -o "$out_dir/fh_bad.tck" --cranial
python3 check_output.py message "does not have this region: ABN" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_bad.tck" --abnormality_deadend
python3 check_output.py missing "$out_dir/fh_bad.tck"
echo
echo
echo "=========="
echo "===Test 82: track --harp"
echo "=========="
echo
echo "--- Some of the streamlines are implausible when all of them are kept ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_none.tck" --harp_keep all
python3 check_output.py count "$trekker" "$out_dir/th_none.tck" 200
python3 check_output.py runs "$trekker" harp "$out_dir/th_none.tck" "$out_dir/inputs/track_L2.vtk" "$out_dir/th_none.int64" --out_counts "$out_dir/th_none.csv"
python3 check_output.py contains "$out_dir/th_none.csv" "Breaks rule 2 (CSF),0"
echo "--- Only the plausible streamlines are kept, and seed_count is the number of these ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_harp.tck"
python3 check_output.py count "$trekker" "$out_dir/th_harp.tck" 200
python3 check_output.py runs "$trekker" harp "$out_dir/th_harp.tck" "$out_dir/inputs/track_L2.vtk" "$out_dir/th_harp.int64" --out_counts "$out_dir/th_harp.csv"
python3 check_output.py contains "$out_dir/th_harp.csv" "L2 plausible,200"
python3 check_output.py contains "$out_dir/th_harp.json" "Discarded by HARP L1"
python3 check_output.py contains "$out_dir/th_harp.json" "Discarded by HARP L2"
python3 check_output.py contains "$out_dir/th_harp.json" "Discarded by HARP L8"
python3 check_output.py contains "$out_dir/th_harp.json" "Discarded by HARP unkeep\": 0"
python3 check_output.py contains "$out_dir/th_harp.json" "Required region not found\": 0"
python3 check_output.py contains "$out_dir/th_harp.json" "Reached discard region\": 0"
python3 check_output.py contains "$out_dir/th_harp.json" "Rule 3 (END)"
python3 check_output.py contains "$out_dir/th_harp.json" "Rule 5 (trj2)"
echo "--- Selected connections and rules ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_trj2.tck" --harp_keep trj2
python3 check_output.py count "$trekker" "$out_dir/th_trj2.tck" 200
python3 check_output.py runs "$trekker" harp "$out_dir/th_trj2.tck" "$out_dir/inputs/track_L2.vtk" "$out_dir/th_trj2.int64" --out_counts "$out_dir/th_trj2.csv"
python3 check_output.py contains "$out_dir/th_trj2.csv" "-5,0,trj2,200"
echo "--- The segmentation can also be an image ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.nii.gz" --seed_count 200 -o "$out_dir/th_img.tck"
python3 check_output.py count "$trekker" "$out_dir/th_img.tck" 200
python3 check_output.py runs "$trekker" harp "$out_dir/th_img.tck" "$out_dir/inputs/track_L2.nii.gz" "$out_dir/th_img.int64" --out_counts "$out_dir/th_img.csv"
python3 check_output.py contains "$out_dir/th_img.csv" "201,201,LN_GM___LN_GM,200"
echo "--- Tracking within the gray matter ---"
python3 check_output.py runs "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_gm.tck" --intracortical
python3 check_output.py count "$trekker" "$out_dir/th_gm.tck" 200
python3 check_output.py contains "$out_dir/th_gm.json" 'intracortical": "ON"'
echo "--- Errors ---"
python3 check_output.py message "requires --harp" "$trekker" track "$test_data_dir/FOD.nii.gz" --seed 35,25,24,2 --seed_count 200 -o "$out_dir/th_bad.tck" --harp_keep trj1
python3 check_output.py message "Unknown HARP class" "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_bad.tck" --harp_keep LN_GM-LN_GM,trj99
python3 check_output.py message "requires --harp" "$trekker" track "$test_data_dir/FOD.nii.gz" --seed 35,25,24,2 --seed_count 200 -o "$out_dir/th_bad.tck" --intracortical
python3 check_output.py message "does not have this region: BG" "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_bad.tck" --cranial
python3 check_output.py message "does not have this region: SUB" "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.nii.gz" --seed_count 200 -o "$out_dir/th_bad.tck" --subcortical_deadend
python3 check_output.py message "does not have this region: ABN" "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_bad.tck" --abnormality_deadend
python3 check_output.py message "It must be created with prepHarp" "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/harp_otherField.vtk" --seed_count 200 -o "$out_dir/th_bad.tck"
python3 check_output.py missing "$out_dir/th_bad.tck"
echo
echo
echo "=========="
echo "===Test 83: Validation of HARP files"
echo "=========="
echo
echo "--- Missing file ---"
python3 check_output.py message "File does not exist" "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/no_such_harp.vtk" --seed_count 10 -o "$out_dir/xv_track.tck"
python3 check_output.py message "File does not exist" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/no_such_harp.vtk" -o "$out_dir/xv_filter.tck"
python3 check_output.py message "File does not exist" "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/no_such_harp.vtk" "$out_dir/xv_harp.int64"
echo "--- No labels ---"
python3 check_output.py message "must have an integer field" "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$test_data_dir/L_LGN.vtk" --seed_count 10 -o "$out_dir/xv_track.tck"
python3 check_output.py message "must have an integer field" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$test_data_dir/L_LGN.vtk" -o "$out_dir/xv_filter.tck"
python3 check_output.py message "must have an integer field" "$trekker" harp "$out_dir/inputs/harp.tck" "$test_data_dir/L_LGN.vtk" "$out_dir/xv_harp.int64"
echo "--- A region is not closed ---"
python3 check_output.py message "LN_WM is not closed" "$trekker" track "$test_data_dir/FOD.nii.gz" --harp "$out_dir/inputs/harp_open.vtk" --seed_count 10 -o "$out_dir/xv_track.tck"
python3 check_output.py message "LN_WM is not closed" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_open.vtk" -o "$out_dir/xv_filter.tck"
python3 check_output.py message "LN_WM is not closed" "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_open.vtk" "$out_dir/xv_harp.int64"
python3 check_output.py missing "$out_dir/xv_track.tck"
python3 check_output.py missing "$out_dir/xv_filter.tck"
python3 check_output.py missing "$out_dir/xv_harp.int64"
echo "--- A region can have holes, which are closed surfaces with flipped faces ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp_hole.tck" "$out_dir/inputs/harp_hole.vtk" "$out_dir/xv_hole.int64"
python3 check_output.py same "$out_dir/xv_hole.int64" "$out_dir/inputs/harp_hole.int64"
echo
echo
echo "=========="
echo "===Test 84: prepHarp"
echo "=========="
echo
echo "--- Level 2 image ---"
python3 check_output.py runs "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_L2.nii.gz" --type image --level 2
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 0 1 1 0 1
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 1 1 1 0 201
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 2 1 1 0 501
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 3 1 1 0 501
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 4 1 1 0 502
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 5 1 1 0 502
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 6 1 1 0 202
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 7 1 1 0 4
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 8 1 1 0 6
python3 check_output.py voxel "$out_dir/ph_L2.nii.gz" 9 1 1 0 301
echo "--- Level 1 image ---"
python3 check_output.py runs "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_L1.nii.gz" --type image --level 1
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 0 1 1 0 1
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 1 1 1 0 2
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 2 1 1 0 5
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 3 1 1 0 5
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 4 1 1 0 5
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 5 1 1 0 5
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 6 1 1 0 2
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 7 1 1 0 4
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 8 1 1 0 6
python3 check_output.py voxel "$out_dir/ph_L1.nii.gz" 9 1 1 0 3
echo "--- Default level is 2 ---"
python3 check_output.py runs "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_default.nii.gz" --type image
python3 check_output.py same "$out_dir/ph_default.nii.gz" "$out_dir/ph_L2.nii.gz"
echo "--- Abnormality does not replace gray matter and brain stem ---"
python3 check_output.py runs "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_abn.nii.gz" --type image --abnormality "$out_dir/inputs/abnormality.vtk"
python3 check_output.py voxel "$out_dir/ph_abn.nii.gz" 1 1 1 0 201
python3 check_output.py voxel "$out_dir/ph_abn.nii.gz" 2 1 1 0 7
python3 check_output.py voxel "$out_dir/ph_abn.nii.gz" 5 1 1 0 7
python3 check_output.py voxel "$out_dir/ph_abn.nii.gz" 6 1 1 0 202
python3 check_output.py voxel "$out_dir/ph_abn.nii.gz" 7 1 1 0 4
python3 check_output.py voxel "$out_dir/ph_abn.nii.gz" 8 1 1 0 6
echo "--- Errors ---"
python3 check_output.py message "lh.pial was not found" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.vtk"
python3 check_output.py message "only vtk is supported" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.nii.gz"
python3 check_output.py message "only nii/nii.gz are supported" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.vtk" --type image
python3 check_output.py message "can only be used with --type surface" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.nii.gz" --type image --faceArea 1
python3 check_output.py message "--level" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.nii.gz" --type image --level 3
python3 check_output.py message "aparc+aseg.mgz was not found" "$trekker" prepHarp "$out_dir/inputs" "$out_dir/ph_bad.nii.gz" --type image
python3 check_output.py missing "$out_dir/ph_bad.nii.gz"
python3 check_output.py missing "$out_dir/ph_bad.vtk"
echo
echo
echo "=========="
echo "===Test 85: harp with surfaces and images"
echo "=========="
echo
echo "--- Surface and image, level 1 ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_L1.vtk" "$out_dir/hl_L1s.int64" --out_coarse_labels "$out_dir/hl_L1s.int32" --out_counts "$out_dir/hl_L1s.csv"
python3 check_output.py same "$out_dir/hl_L1s.int64" "$out_dir/inputs/harp_L1.int64"
python3 check_output.py same "$out_dir/hl_L1s.int32" "$out_dir/inputs/harp_L1_coarse.int32"
python3 check_output.py contains "$out_dir/hl_L1s.csv" "L1 plausible,8"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_L1.nii.gz" "$out_dir/hl_L1i.int64" --out_coarse_labels "$out_dir/hl_L1i.int32"
python3 check_output.py same "$out_dir/hl_L1i.int64" "$out_dir/inputs/harp_L1.int64"
python3 check_output.py same "$out_dir/hl_L1i.int32" "$out_dir/inputs/harp_L1_coarse.int32"
echo "--- Image, level 2. Test 80 has the surface ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_L2.nii.gz" "$out_dir/hl_L2i.int64" --out_coarse_labels "$out_dir/hl_L2i.int32"
python3 check_output.py same "$out_dir/hl_L2i.int64" "$out_dir/inputs/harp_labels.int64"
python3 check_output.py same "$out_dir/hl_L2i.int32" "$out_dir/inputs/harp_coarse.int32"
echo "--- Outputs of prepHarp can be used directly ---"
python3 check_output.py runs "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/hl_fs_L1.nii.gz" --type image --level 1
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/hl_fs_L1.nii.gz" "$out_dir/hl_fs_L1.int64"
python3 check_output.py runs "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/hl_fs_L2.nii.gz" --type image --level 2
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/hl_fs_L2.nii.gz" "$out_dir/hl_fs_L2.int64"
echo "--- Other files can not be used ---"
python3 check_output.py message "It must be created with prepHarp" "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_otherField.vtk" "$out_dir/hl_bad.int64"
python3 check_output.py message "Label 41 is not for any HARP region" "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_unknown.nii.gz" "$out_dir/hl_bad.int64"
python3 check_output.py message "must be a .vtk, .nii or .nii.gz file" "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/fs_aseg/mri/aparc+aseg.mgz" "$out_dir/hl_bad.int64"
python3 check_output.py missing "$out_dir/hl_bad.int64"
echo
echo
echo "=========="
echo "===Test 86: images with the same name (.nii and .nii.gz)"
echo "=========="
echo
echo "--- Each file is read with its own values ---"
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/twin.nii.gz" add 10 -o "$out_dir/twin_gz.nii.gz"
python3 check_output.py voxel "$out_dir/twin_gz.nii.gz" 1 1 1 0 11
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/twin.nii" add 10 -o "$out_dir/twin_nii.nii.gz"
python3 check_output.py voxel "$out_dir/twin_nii.nii.gz" 1 1 1 0 12
echo
echo
echo "=========="
echo "===Test 87: attempts of --seed_trials with --oneSided"
echo "=========="
echo
echo "--- Seeds between the two regions can not satisfy both rules, so some streamlines need another attempt ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/lines.tck" -o "$out_dir/st_1.tck" --seed_trials 1 --seed 5,0,0,4.9 --oneSided -p require_entry 3,0,0,0.6 -p require_entry 7,0,0,0.6
python3 check_output.py count "$trekker" "$out_dir/st_1.tck" 60 190
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/lines.tck" -o "$out_dir/st_50.tck" --seed_trials 50 --seed 5,0,0,4.9 --oneSided -p require_entry 3,0,0,0.6 -p require_entry 7,0,0,0.6
python3 check_output.py count "$trekker" "$out_dir/st_50.tck" 200
echo
echo
echo "=========="
echo "===Completed tests"
echo "=========="
echo

# Exit code of the script is 1 if there are failed checks
python3 check_output.py summary
