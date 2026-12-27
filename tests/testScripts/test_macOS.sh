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
out_dir="$results_dir/checked"
FOD_L="$out_dir/inputs/FOD_L.nii"
FOD_R="$out_dir/inputs/FOD_R.nii"

# Results of all checks are collected in this file
export TREKKER_TEST_RESULTS="$results_dir/check_results.txt"

# --- Function to run Trekker. It counts as a failed check if Trekker crashes or doesn't finish ---
run_trekker() {
  python3 check_output.py finishes "${trekker}" "$@"
}

# --- Main Script ---

mkdir -p "$results_dir"
rm -f "$TREKKER_TEST_RESULTS"

# Outputs are written in an empty folder, so that existing files don't affect the checks
# Each check prints either PASSED or FAILED
rm -rf "${results_dir:?}/checked"
mkdir -p "$out_dir"
python3 make_test_inputs.py "$test_data_dir" "$out_dir/inputs"

# Inputs that are used in several tests. Tracking is much faster with small FOD images: FOD_L is around the left LGN and V1, and FOD_R is around 35,25,24 mm
python3 check_output.py runs "$trekker" image crop "$test_data_dir/FOD.nii.gz" "$FOD_L" -i 21 81 -j 17 106 -k 22 94
python3 check_output.py runs "$trekker" image crop "$test_data_dir/FOD.nii.gz" "$FOD_R" -i 76 129 -j 77 150 -k 50 107
cp "$test_data_dir/L_LGN.vtk" "$out_dir/LGN_label.vtk"
python3 check_output.py runs "$trekker" fieldImport "$out_dir/LGN_label.vtk" "$out_dir/inputs/vert_ones.int" VERTEX int 1 label


echo
echo
echo "=========="
echo "===Test 1: help of all commands"
echo "=========="
echo
for command in addColor convert derivative diff dMRI fieldExport fieldImport fieldRemove filter harp image info merge prepHarp prepSuperpeaks purifibre report resample select surface track track2img track2surf transform; do
  python3 check_output.py prints "Usage:" "$trekker" $command
done


echo
echo
echo "=========="
echo "===Test 2: formats of tractograms, and files without streamlines"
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
echo "--- Files without streamlines ---"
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
echo "===Test 3: existing files and inputs are not overwritten, and exit codes"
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
echo "--- Inputs are not overwritten ---"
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
python3 check_output.py fails "$trekker" merge "$out_dir/same_tck.tck" --include "$out_dir/same_tck.tck" "$test_data_dir/random_1K.vtk" -f
python3 check_output.py same "$out_dir/same_tck.tck" "$out_dir/same_tck_copy.tck"
python3 check_output.py fails "$trekker" convert "$out_dir/same_trx.trx" "$out_dir/same_trx.trx" -f
python3 check_output.py fails "$trekker" merge "$out_dir/same_trx.trx" --include "$out_dir/same_trx.trx" "$test_data_dir/random_1K.vtk" -f
python3 check_output.py same "$out_dir/same_trx.trx" "$out_dir/same_trx_copy.trx"
python3 check_output.py fails "$trekker" diff "$out_dir/same_vtk.vtk" "$test_data_dir/random_1K.vtk" --out_diff "$out_dir/same_vtk.vtk" -f
python3 check_output.py fails "$trekker" track "$FOD_L" -o "$out_dir/same_vtk.vtk" --seed "$out_dir/same_vtk.vtk" --seed_count 10 -f
python3 check_output.py same "$out_dir/same_vtk.vtk" "$out_dir/same_vtk_copy.vtk"
echo "--- Output is not an input here, so it should be overwritten ---"
python3 check_output.py runs "$trekker" convert "$out_dir/same_vtk.vtk" "$out_dir/same_vtk_copy.vtk" -f
python3 check_output.py count "$trekker" "$out_dir/same_vtk_copy.vtk" 500
echo "--- Exit codes ---"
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
echo "===Test 4: select, merge, diff and resample"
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
run_trekker convert "$out_dir/sel_first.vtk" "$out_dir/sel_first.trx" -v error
run_trekker merge "$out_dir/merge.vtk" --include "$out_dir/sel_first.vtk" "$out_dir/sel_last.vtk" -v error
run_trekker merge "$out_dir/merge_wildcard.vtk" --include "$out_dir/sel_*.vtk" --exclude "$out_dir/sel_mask.vtk" "$out_dir/sel_label.vtk" "$out_dir/sel_random.vtk" -v error
run_trekker merge "$out_dir/merge_trx.vtk" --include "$out_dir/sel_first.trx" "$out_dir/sel_last.vtk" -v error
python3 check_output.py count "$trekker" "$out_dir/merge.vtk" 1000
python3 check_output.py count "$trekker" "$out_dir/merge_wildcard.vtk" 1000
python3 check_output.py count "$trekker" "$out_dir/merge_trx.vtk" 1000
run_trekker diff "$test_data_dir/random_1K.vtk" "$out_dir/sel_first.vtk" --out_diff "$out_dir/diff_different.vtk" --out_same "$out_dir/diff_same.vtk" -v error
python3 check_output.py count "$trekker" "$out_dir/diff_different.vtk" 600
python3 check_output.py count "$trekker" "$out_dir/diff_same.vtk" 400
run_trekker resample "$test_data_dir/random_1K.vtk" "$out_dir/resample_size.vtk" --stepSize 1 -v error
run_trekker resample "$test_data_dir/random_1K.vtk" "$out_dir/resample_count.vtk" --stepCount 20 -v error
python3 check_output.py count "$trekker" "$out_dir/resample_size.vtk" 1000
python3 check_output.py points "$trekker" "$out_dir/resample_size.vtk" 145000 146500
python3 check_output.py points "$trekker" "$out_dir/resample_count.vtk" 20000


echo
echo
echo "=========="
echo "===Test 5: transform tractograms and surfaces"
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
echo "===Test 6: fields and groups of tractograms"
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
echo "--- Fields of .trx files are kept by select ---"
run_trekker select "$out_dir/conv.trx" "$out_dir/trx_100.trx" --ordered 1 100 -v error
run_trekker addColor "$out_dir/conv.trx" "$out_dir/trx_color.trx" -v error
run_trekker fieldImport "$out_dir/trx_color.trx" "$out_dir/inputs/weights_2.float" STREAMLINE float 1 weight -v error
run_trekker select "$out_dir/trx_color.trx" "$out_dir/trx_color_50.trx" --ordered 1 50 -v error
python3 check_output.py count "$trekker" "$out_dir/trx_color_50.trx" 50
python3 check_output.py field "$trekker" "$out_dir/trx_color_50.trx" RGB
python3 check_output.py field "$trekker" "$out_dir/trx_color_50.trx" weight
run_trekker fieldExport "$out_dir/trx_color_50.trx" "$out_dir/trx_weight.csv" --fields weight -v error
python3 check_output.py lines "$out_dir/trx_weight.csv" 51
run_trekker fieldRemove "$out_dir/trx_color.trx" weight -v error
python3 check_output.py nofield "$trekker" "$out_dir/trx_color.trx" weight
python3 check_output.py field "$trekker" "$out_dir/trx_color.trx" RGB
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
echo "===Test 7: track2img and image map2track"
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
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_template.nii.gz" --feature segmentLength --template "$out_dir/inputs/img_x.nii.gz" --templateUpsample 2 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_bbox.nii.gz" --feature segmentLength --bbox -10 10 -10 10 -10 10 2 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_voxDim.nii.gz" --feature segmentLength --voxDim 2 3 4 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_mask.nii.gz" --feature segmentLength --template "$test_data_dir/L_LGN.nii.gz" --mask "$test_data_dir/L_LGN_mask.nii.gz" --maskLabel 1 -v error
run_trekker track2img "$test_data_dir/random_1K.vtk" "$out_dir/img_smooth.nii.gz" --feature segmentLength --voxDim 4 --anisotropicSmoothing 2 10 -v error
python3 check_output.py sum "$out_dir/img_count.nii.gz" 100000 300000
python3 check_output.py sum "$out_dir/img_length.nii.gz" 142000 142400
python3 check_output.py sum "$out_dir/img_length_weighted.nii.gz" 284000 284800
python3 check_output.py sum "$out_dir/img_DEC.nii.gz" 213000 213900
python3 check_output.py sum "$out_dir/img_DEC_weighted.nii.gz" 426000 427800
python3 check_output.py sum "$out_dir/img_template.nii.gz" 3400 3425
python3 check_output.py sum "$out_dir/img_bbox.nii.gz" 100 1000
python3 check_output.py sum "$out_dir/img_voxDim.nii.gz" 142000 142400
python3 check_output.py sum "$out_dir/img_mask.nii.gz" 1 100
python3 check_output.py exists "$out_dir/img_smooth.nii.gz"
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
echo "===Test 8: track2surf and purifibre"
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
run_trekker purifibre "$test_data_dir/random_1K.vtk" "$out_dir/purifibre.vtk" --purify 10 --trim 20 --voxDim 5 --anisotropicSmoothing 2 10 --sphericalSmoothing 10 --save_fico "$out_dir/purifibre_fico.vtk" -v error
python3 check_output.py count "$trekker" "$out_dir/purifibre.vtk" 900
python3 check_output.py count "$trekker" "$out_dir/purifibre_fico.vtk" 1000
python3 check_output.py field "$trekker" "$out_dir/purifibre_fico.vtk" FICO


echo
echo
echo "=========="
echo "===Test 9: surface commands"
echo "=========="
echo
run_trekker merge "$out_dir/su_two.vtk" --include "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk" -v error
run_trekker surface splitConnectedComponents "$out_dir/su_two.vtk" "$out_dir/su_part" -v error
run_trekker surface remesh "$test_data_dir/L_V1.vtk" "$out_dir/su_remesh.vtk" --vertexCount 1000 -v error
run_trekker surface smooth "$out_dir/su_remesh.vtk" "$out_dir/su_smooth.vtk" -i 5 -v error
run_trekker surface repair "$test_data_dir/L_V1.vtk" "$out_dir/su_repair.vtk" --singleClosed -v error
run_trekker surface inflate "$test_data_dir/L_LGN.vtk" "$out_dir/su_inflate.vtk" -i 1 -v error
run_trekker surface shiftVerticesBetweenSurfaces "$test_data_dir/L_LGN.vtk" "$out_dir/su_inflate.vtk" "$out_dir/su_shift.vtk" -s 0.5 -v error
run_trekker surface flipNorm "$test_data_dir/L_LGN.vtk" "$out_dir/su_flip.vtk" -v error
python3 check_output.py volume "$trekker" "$out_dir/su_flip.vtk" 455 459
run_trekker surface replaceVertices -f "$out_dir/su_flip.vtk" "$out_dir/su_inflate.vtk" -v error
python3 check_output.py vertices "$trekker" "$out_dir/su_part_1.vtk" 402 4134
python3 check_output.py vertices "$trekker" "$out_dir/su_part_2.vtk" 402 4134
python3 check_output.py vertices "$trekker" "$out_dir/su_remesh.vtk" 990 1010
python3 check_output.py vertices "$trekker" "$out_dir/su_smooth.vtk" 990 1010
python3 check_output.py vertices "$trekker" "$out_dir/su_repair.vtk" 4000 4300
python3 check_output.py vertices "$trekker" "$out_dir/su_inflate.vtk" 402
python3 check_output.py vertices "$trekker" "$out_dir/su_shift.vtk" 402
python3 check_output.py vertices "$trekker" "$out_dir/su_flip.vtk" 402
echo "--- Curvature, and selecting vertices with a field ---"
cp "$test_data_dir/L_LGN.vtk" "$out_dir/su_fields.vtk"
run_trekker surface curvature "$out_dir/su_fields.vtk" cur -v error
run_trekker surface selectVertices "$out_dir/su_fields.vtk" "$out_dir/su_select.vtk" --field cur_H --range 0.18 1000 -v error
run_trekker surface removeVertices "$out_dir/su_fields.vtk" "$out_dir/su_remove.vtk" --field cur_H --range 0.18 1000 -v error
python3 check_output.py vertices "$trekker" "$out_dir/su_select.vtk" 204
python3 check_output.py vertices "$trekker" "$out_dir/su_remove.vtk" 198
echo "--- Volume of the LGN is 457 mm3 ---"
run_trekker surface map2image "$test_data_dir/L_LGN.vtk" "$out_dir/su_mask.nii.gz" --mode mask -v error
run_trekker surface map2image "$test_data_dir/L_LGN.vtk" "$out_dir/su_pvf.nii.gz" --mode pvf --voxDim 0.5 -v error
python3 check_output.py sum "$out_dir/su_mask.nii.gz" 455 457
python3 check_output.py sum "$out_dir/su_pvf.nii.gz" 3600 3720
echo "--- Flux values are between 0 and 1, so all the vertices are selected ---"
run_trekker surface calcFiberFlux "$out_dir/su_fields.vtk" "$FOD_L" flux -v error
run_trekker surface selectVertices "$out_dir/su_fields.vtk" "$out_dir/su_flux.vtk" --field vertex_flux --range 0 1 -v error
python3 check_output.py vertices "$trekker" "$out_dir/su_flux.vtk" 402


echo
echo
echo "=========="
echo "===Test 10: convert, merge, diff and fields of surfaces"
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
python3 check_output.py message "requires exactly two" "$trekker" merge "$out_dir/ms_bad.vtk" --include "$out_dir/ms_front.vtk" "$test_data_dir/random_1K.vtk" --glue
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
echo "--- Glued surface does not have flipped faces, which look like holes ---"
python3 check_output.py holes "$trekker" "$out_dir/ms_glue.vtk" 0


echo
echo
echo "=========="
echo "===Test 11: image commands"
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
echo "--- Values must be the same after the image is converted to .mgz and back ---"
python3 check_output.py runs "$trekker" convert "$out_dir/inputs/img_u8.nii.gz" "$out_dir/convert.mgz"
python3 check_output.py runs "$trekker" convert "$out_dir/convert.mgz" "$out_dir/convert_back.nii.gz"
python3 check_output.py close "$out_dir/convert_back.nii.gz" "$out_dir/inputs/img_u8.nii.gz" 0
python3 check_output.py runs "$trekker" info "$out_dir/convert.mgz"
python3 check_output.py fails "$trekker" convert "$out_dir/inputs/img_u8.nii.gz" "$out_dir/convert_wrong.vtk"
python3 check_output.py fails "$trekker" convert "$out_dir/inputs/img_u8.nii.gz" "$out_dir/convert_wrong.nii.gz" --ascii
python3 check_output.py missing "$out_dir/convert_wrong.vtk"
python3 check_output.py missing "$out_dir/convert_wrong.nii.gz"
echo "--- Images with the same name (.nii and .nii.gz) are read with their own values ---"
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/twin.nii.gz" add 10 -o "$out_dir/twin_gz.nii.gz"
python3 check_output.py voxel "$out_dir/twin_gz.nii.gz" 1 1 1 0 11
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/twin.nii" add 10 -o "$out_dir/twin_nii.nii.gz"
python3 check_output.py voxel "$out_dir/twin_nii.nii.gz" 1 1 1 0 12


echo
echo
echo "=========="
echo "===Test 12: dMRI reconstruction of a small phantom"
echo "=========="
echo
run_trekker dMRI recon tran_shi_2015 "$out_dir/inputs/dMRI.nii.gz" "$out_dir/recon_FOD.nii.gz" "$out_dir/recon_tissue.nii.gz" --mask "$out_dir/inputs/dMRI_mask.nii.gz" --gradient "$out_dir/inputs/dMRI.bval" "$out_dir/inputs/dMRI.bvec" --order 4 -v error
python3 check_output.py exists "$out_dir/recon_FOD.nii.gz" "$out_dir/recon_tissue.nii.gz"
run_trekker info "$out_dir/recon_FOD.nii.gz"


echo
echo
echo "=========="
echo "===Test 13: derivative"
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
echo "===Test 14: prepSuperpeaks"
echo "=========="
echo
echo "--- Both hemispheres from a Freesurfer folder ---"
python3 check_output.py runs "$trekker" prepSuperpeaks "$out_dir/inputs/fs" --out_labels "$out_dir/ps_labels.nii.gz" --out_dist "$out_dir/ps_dist.nii.gz" --out_depth "$out_dir/ps_depth.nii.gz" --out_superpeaks "$out_dir/ps_peaks.nii.gz" --out_superbias "$out_dir/ps_superbias.nii.gz" --out_WM_surf "$out_dir/ps_WM.vtk" --out_deepWM_surf "$out_dir/ps_deepWM.vtk"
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
echo "--- Superbias is between 0 and 1 in superficial white matter, and NaN elsewhere ---"
python3 check_output.py voxel "$out_dir/ps_superbias.nii.gz" 48 20 32 0 nan nan
python3 check_output.py voxel "$out_dir/ps_superbias.nii.gz" 48 19 32 0 0.50 0.60
python3 check_output.py voxel "$out_dir/ps_superbias.nii.gz" 48 18 32 0 0.99 1.00
python3 check_output.py voxel "$out_dir/ps_superbias.nii.gz" 48 17 32 0 nan nan
echo "--- Labels depend on the minimum thickness. The sum is between 53400 and 54400 if the option is not used ---"
python3 check_output.py runs "$trekker" prepSuperpeaks "$out_dir/inputs/fs" --minSup 5 --out_labels "$out_dir/ps_min5.nii.gz"
python3 check_output.py sum "$out_dir/ps_min5.nii.gz" 62000 63200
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
echo "===Test 15: track with superpeaks and parameter images"
echo "=========="
echo
echo "--- Superpeaks are along the x axis, and only they are used ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/sp_1.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superpeaks "$out_dir/inputs/superpeaks.nii.gz" --superbias "$out_dir/inputs/superbias.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/sp_1.tck" 450 500
python3 check_output.py span "$out_dir/sp_1.tck" x 30 46
python3 check_output.py span "$out_dir/sp_1.tck" y 0 8
python3 check_output.py span "$out_dir/sp_1.tck" z 0 8
echo "--- Superpeaks are not used when the bias is 0 ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/sp_0.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superpeaks "$out_dir/inputs/superpeaks.nii.gz" --superbias "$out_dir/inputs/superbias_0.nii.gz"
python3 check_output.py span "$out_dir/sp_0.tck" y 10 42
echo "--- Superpeaks are not used where the bias is NaN ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/sp_nan.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superpeaks "$out_dir/inputs/superpeaks.nii.gz" --superbias "$out_dir/inputs/superbias_nan.nii.gz"
python3 check_output.py span "$out_dir/sp_nan.tck" y 10 42
echo "--- Errors ---"
python3 check_output.py message "--superpeaks requires" "$trekker" track "$FOD_R" -o "$out_dir/sp_bad.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superpeaks "$out_dir/inputs/superpeaks.nii.gz"
python3 check_output.py message "requires --superpeaks" "$trekker" track "$FOD_R" -o "$out_dir/sp_bad.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --superbias "$out_dir/inputs/superbias.nii.gz"
python3 check_output.py missing "$out_dir/sp_bad.tck"
echo "--- Streamlines pass through deep white matter, where tracking is as usual. FOD is not mixed up with the values of the parameter before it ---"
python3 check_output.py runs "$trekker" track --minDataSupport 0.001 0.01 --minRadiusOfCurvature 0.1 0.5 --stepSize 0.005 0.025 --writeStepSize 0.1 0.5 --probeLength 0.05 0.25 "$FOD_R" -o "$out_dir/tp_through.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/ps_peaks.nii.gz" --superbias "$out_dir/ps_superbias.nii.gz"
python3 check_output.py span "$out_dir/tp_through.tck" z 10 110
echo "--- Streamlines stop at deep white matter if the first of the three values, which is used where superbias is NaN, is 100 ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/tp.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/ps_peaks.nii.gz" --superbias "$out_dir/ps_superbias.nii.gz" --minDataSupport 100 0.001 0.01 --minRadiusOfCurvature 0.1 0.5 --stepSize 0.005 0.025 --writeStepSize 0.1 0.5 --probeLength 0.05 0.25 --probeCount 2 6 --probeRadius 0 0.05
python3 check_output.py count "$trekker" "$out_dir/tp.tck" 100 200
python3 check_output.py inside "$out_dir/tp.tck" z 8 16
python3 check_output.py json "$out_dir/tp.json"
python3 check_output.py contains "$out_dir/tp.json" "0.001,0.01"
echo "--- Superbias can be used as the seed image ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/tp_seed.tck" --seed "$out_dir/ps_superbias.nii.gz" --seed_count 100 --maxlength 50 --superpeaks "$out_dir/ps_peaks.nii.gz" --superbias "$out_dir/ps_superbias.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/tp_seed.tck" 50 100
echo "--- Errors ---"
python3 check_output.py message "require --superpeaks" "$trekker" track "$FOD_R" -o "$out_dir/tp_bad.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --minDataSupport 0.001 0.01
python3 check_output.py message "At most three numbers" "$trekker" track "$FOD_R" -o "$out_dir/tp_bad.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/ps_peaks.nii.gz" --superbias "$out_dir/ps_superbias.nii.gz" --minDataSupport 1 2 3 4
python3 check_output.py message "must be integers" "$trekker" track "$FOD_R" -o "$out_dir/tp_bad.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/ps_peaks.nii.gz" --superbias "$out_dir/ps_superbias.nii.gz" --probeCount 1.5 4
python3 check_output.py message "is too small" "$trekker" track "$FOD_R" -o "$out_dir/tp_bad.tck" --seed 16,0,13,1 --seed_count 200 --maxlength 50 --superpeaks "$out_dir/ps_peaks.nii.gz" --superbias "$out_dir/ps_superbias.nii.gz" --stepSize 0 0.1
python3 check_output.py missing "$out_dir/tp_bad.tck"
echo "--- Superpeaks are used even when they are very short ---"
python3 check_output.py runs "$trekker" image math "$out_dir/inputs/superpeaks.nii.gz" mult 1e-10 -o "$out_dir/tp_short.nii.gz"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/tp_short.tck" --seed 35,25,24,2 --seed_count 200 --maxlength 20 --stopAtMax --superpeaks "$out_dir/tp_short.nii.gz" --superbias "$out_dir/inputs/superbias.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/tp_short.tck" 100 200
echo "--- Parameter images ---"
echo "--- Tracking stops where x is larger than 43 mm, since minDataSupport is 100 there ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/pi_img.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport "$out_dir/inputs/param_100_half.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/pi_img.tck" 450 500
python3 check_output.py inside "$out_dir/pi_img.tck" x 10 43.5
echo "--- The same with an image that is NaN elsewhere, where the number is used ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/pi_nan.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport "0.05,$out_dir/inputs/param_100_nan.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/pi_nan.tck" 450 500
python3 check_output.py inside "$out_dir/pi_nan.tck" x 10 43.5
python3 check_output.py json "$out_dir/pi_nan.json"
echo "--- Number is 100, and it is used where the image is NaN ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/pi_nan100.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport "100,$out_dir/inputs/param_half_nan.nii.gz"
python3 check_output.py count "$trekker" "$out_dir/pi_nan100.tck" 450 500
python3 check_output.py inside "$out_dir/pi_nan100.tck" x 10 43.5
echo "--- Number is also used outside of the image ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/pi_small.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport "100,$out_dir/inputs/param_small.nii.gz"
python3 check_output.py inside "$out_dir/pi_small.tck" x 10 43.5
echo "--- Number is used everywhere, and it can have an exponent ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/pi_num.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --minDataSupport 5e-2
python3 check_output.py inside "$out_dir/pi_num.tck" x 10 60
python3 check_output.py span "$out_dir/pi_num.tck" x 16 42
echo "--- Image values that can not be used are replaced with the defaults ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/pi_zero.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --stepSize "$out_dir/inputs/param_0.nii.gz" --writeStepSize "$out_dir/inputs/param_0.nii.gz" --minRadiusOfCurvature "$out_dir/inputs/param_0.nii.gz" --maxEstInterval "$out_dir/inputs/param_0.nii.gz" --initMaxEstTrials "$out_dir/inputs/param_0.nii.gz" --propMaxEstTrials "$out_dir/inputs/param_0.nii.gz" --maxSamplingPerStep "$out_dir/inputs/param_0.nii.gz" --probeLength "$out_dir/inputs/param_0.nii.gz" --probeQuality "$out_dir/inputs/param_0.nii.gz" --probeCount "$out_dir/inputs/param_0.nii.gz" --useLegacySampling
python3 check_output.py count "$trekker" "$out_dir/pi_zero.tck" 400 500
echo "--- Defaults are used where images are NaN ---"
python3 check_output.py runs "$trekker" track "$FOD_R" -o "$out_dir/pi_allnan.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --stepSize "$out_dir/inputs/param_nan.nii.gz" --writeStepSize "$out_dir/inputs/param_nan.nii.gz" --minRadiusOfCurvature "$out_dir/inputs/param_nan.nii.gz" --maxEstInterval "$out_dir/inputs/param_nan.nii.gz" --initMaxEstTrials "$out_dir/inputs/param_nan.nii.gz" --propMaxEstTrials "$out_dir/inputs/param_nan.nii.gz" --maxSamplingPerStep "$out_dir/inputs/param_nan.nii.gz" --probeLength "$out_dir/inputs/param_nan.nii.gz" --probeQuality "$out_dir/inputs/param_nan.nii.gz" --probeCount "$out_dir/inputs/param_nan.nii.gz" --useLegacySampling
python3 check_output.py count "$trekker" "$out_dir/pi_allnan.tck" 400 500
echo "--- Errors ---"
python3 check_output.py message "nor an existing image" "$trekker" track "$FOD_R" -o "$out_dir/pi_bad.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --stepSize missing.nii.gz
python3 check_output.py message "before the comma is not an integer" "$trekker" track "$FOD_R" -o "$out_dir/pi_bad.tck" --seed 35,25,24,2 --seed_count 500 --maxlength 20 --stopAtMax --probeCount "2.5,$out_dir/inputs/param_0.nii.gz"
python3 check_output.py missing "$out_dir/pi_bad.tck"


echo
echo
echo "=========="
echo "===Test 16: track: outputs, seeds and parameters"
echo "=========="
echo
echo "--- Whole-brain FOD image ---"
run_trekker track "$test_data_dir/FOD.nii.gz" -o "$out_dir/t_whole.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 -v error
python3 check_output.py count "$trekker" "$out_dir/t_whole.vtk" 190 200
echo "--- Output formats ---"
run_trekker track "$FOD_L" -o "$out_dir/t_vtk.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --saveSeedIndexField --writeStepSize 2 -v error
run_trekker track "$FOD_L" -o "$out_dir/t_tck.tck" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10  -v error
run_trekker track "$FOD_L" -o "$out_dir/t_trx.trx" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10  -v error
run_trekker track "$FOD_L" -o "$out_dir/t_ascii.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --ascii -v error
python3 check_output.py count "$trekker" "$out_dir/t_vtk.vtk" 190 200
python3 check_output.py field "$trekker" "$out_dir/t_vtk.vtk" seedIndex
python3 check_output.py json "$out_dir/t_vtk.json"
python3 check_output.py count "$trekker" "$out_dir/t_tck.tck" 190 200
python3 check_output.py count "$trekker" "$out_dir/t_trx.trx" 190 200
python3 check_output.py count "$trekker" "$out_dir/t_ascii.vtk" 190 200
echo "--- Seeds ---"
run_trekker track "$FOD_L" -o "$out_dir/s_sphere.vtk" --seed -27,-23,-3,2 --seed_count 100 --seed_trials 10 -v error
run_trekker track "$FOD_L" -o "$out_dir/s_image.vtk" --seed "$test_data_dir/L_LGN.nii.gz" --seed_count 100 --seed_trials 10 -v error
run_trekker track "$FOD_L" -o "$out_dir/s_discard.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --discard_seed -27,-23,0,4 -v error
run_trekker track "$FOD_L" -o "$out_dir/s_face.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_faceDensity "$out_dir/inputs/face_density.txt" ascii -v error
run_trekker track "$FOD_L" -o "$out_dir/s_vert.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_vertDensity "$out_dir/inputs/vert_ones.int" int -v error
run_trekker track "$FOD_L" -o "$out_dir/s_field.vtk" --seed "$out_dir/LGN_label.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_fieldDensity label -v error
run_trekker track "$FOD_L" -o "$out_dir/s_norm.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_useSurfNorm -v error
run_trekker track "$FOD_L" -o "$out_dir/s_density.vtk" --seed "$test_data_dir/L_LGN.nii.gz" --seed_density 1 --seed_trials 10 -v error
echo "--- Seeding densities that are zero everywhere should not give any streamlines ---"
run_trekker track "$FOD_L" -o "$out_dir/s_face_zero.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_faceDensity "$out_dir/inputs/face_zeros.txt" ascii -v error
run_trekker track "$FOD_L" -o "$out_dir/s_vert_zero.vtk" --seed "$test_data_dir/L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_vertDensity "$out_dir/inputs/vert_zeros.int" int -v error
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
echo "--- Parameters ---"
run_trekker track "$FOD_L" -o "$out_dir/a_step.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --stepSize 0.1 --minRadiusOfCurvature 1 --minDataSupport 0.1 --dataSupportExponent 2 --ignoreWeakLinks 0.01 --orderOfDirections xYZ -v error
run_trekker track "$FOD_L" -o "$out_dir/a_sampling.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --maxEstInterval 2 --initMaxEstTrials 50 --propMaxEstTrials 20 --maxSamplingPerStep 100 --samplingQuality 4 --useBestAtInit --useLegacySampling -v error
run_trekker track "$FOD_L" -o "$out_dir/a_probe.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --probeLength 0.5 --probeRadius 0.3 --probeCount 3 --probeQuality 5 --dontDiscretizeFod -v error
python3 check_output.py count "$trekker" "$out_dir/a_step.vtk" 100 200
python3 check_output.py count "$trekker" "$out_dir/a_sampling.vtk" 100 200
python3 check_output.py count "$trekker" "$out_dir/a_probe.vtk" 100 200
echo "--- Streamlines that stop at the maximum length are counted. Almost all of the 150 streamlines are longer than 10 mm, so the count is between 100 and 150 ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --seed 35,25,24,2 --seed_count 150 --maxlength 10 --stopAtMax -o "$out_dir/at_max.tck"
python3 check_output.py contains "$out_dir/at_max.json" "Reached max length\": 1"


echo
echo
echo "=========="
echo "===Test 17: pathways: regions and options of filter"
echo "=========="
echo
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_enter.vtk" -p require_entry "$test_data_dir/L_V1.vtk" --saveDiscarded "$out_dir/f_enter_discarded.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_not_enter.vtk" -p discard_if_enters "$test_data_dir/L_V1.vtk" -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/f_both.vtk" -p require_entry "$test_data_dir/L_LGN.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -v error
python3 check_output.py count "$trekker" "$out_dir/f_enter.vtk" 3265 3275
python3 check_output.py count "$trekker" "$out_dir/f_enter_discarded.vtk" 96725 96735
python3 check_output.py count "$trekker" "$out_dir/f_both.vtk" 625 635
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_label.vtk" -p require_entry "$test_data_dir/L_LGN_mask.nii.gz" label 1 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_pvf.vtk" -p require_entry "$test_data_dir/L_V1.nii.gz" pvf -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_res.vtk" -p require_entry "$test_data_dir/L_V1.vtk" 0.5 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/r_flip.vtk" -p require_entry "$test_data_dir/L_V1.vtk" flipNormals -v error
python3 check_output.py count "$trekker" "$out_dir/r_label.vtk" 1908 1920
python3 check_output.py count "$trekker" "$out_dir/r_pvf.vtk" 4617 4629
python3 check_output.py count "$trekker" "$out_dir/r_res.vtk" 3265 3275
python3 check_output.py count "$trekker" "$out_dir/r_flip.vtk" 2323 2333
echo "--- Regions defined with a field of the surface, with a label file, and with a disc on the surface ---"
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
echo "--- Order of the resolution and the disc should not matter ---"
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/rule_disc_2.vtk" -p require_entry "$test_data_dir/L_V1.vtk" 0.5 -10,-80,5,10 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/rule_disc_3.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -10,-80,5,10 0.5 -v error
python3 check_output.py count "$trekker" "$out_dir/rule_disc_2.vtk" 1380 1392
python3 check_output.py count "$trekker" "$out_dir/rule_disc_3.vtk" 1380 1392
echo "--- Length, output and seed options ---"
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
echo "--- --discard_seed ---"
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_V1.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_V1.vtk" 0.5 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_first.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_LGN.vtk" 0.5 --discard_seed "$test_data_dir/L_V1.vtk" 0.5 -v error
run_trekker filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_second.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_V1.vtk" 0.5 --discard_seed "$test_data_dir/L_LGN.vtk" 0.5 -v error
python3 check_output.py count "$trekker" "$out_dir/ds_V1.vtk" 1 100000
python3 check_output.py count "$trekker" "$out_dir/ds_first.vtk" 0
python3 check_output.py count "$trekker" "$out_dir/ds_second.vtk" 0
python3 check_output.py runs "$trekker" track "$FOD_L" -o "$out_dir/ds_label.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 20 --discard_seed "$test_data_dir/L_LGN_mask.nii.gz" label 7
python3 check_output.py message "Invalid surface argument" "$trekker" filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_bad.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk"
python3 check_output.py message "Invalid surface argument" "$trekker" track "$FOD_L" -o "$out_dir/ds_bad.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 20 --discard_seed "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk"
python3 check_output.py message "Unexpected argument after the sphere definition" "$trekker" filter "$test_data_dir/WBT.vtk" -o "$out_dir/ds_bad.vtk" --seed "$test_data_dir/L_LGN.vtk" --discard_seed -27,-23,0,4 -27,-23,0,2
python3 check_output.py message "Unexpected argument after the sphere definition" "$trekker" track "$FOD_L" -o "$out_dir/ds_bad.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 20 --discard_seed -27,-23,0,4 -27,-23,0,2
python3 check_output.py missing "$out_dir/ds_bad.vtk"


echo
echo
echo "=========="
echo "===Test 18: pathways: rules in track and filter"
echo "=========="
echo
python3 check_pathways.py "$trekker" "$FOD_L" "$test_data_dir/L_LGN.vtk" "$test_data_dir/L_V1.vtk" "$test_data_dir/L_V1.nii.gz" "$out_dir/pathways"


echo
echo
echo "=========="
echo "===Test 19: pathways: special cases"
echo "=========="
echo
echo "--- Options of track ---"
run_trekker track "$FOD_L" -o "$out_dir/p_length.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --minlength 20 --maxlength 60 -v error
run_trekker track "$FOD_L" -o "$out_dir/p_stopAtMax.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --maxlength 20 --stopAtMax -v error
run_trekker track "$FOD_L" -o "$out_dir/p_skipSeed.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --oneSided --skipSeed -v error
run_trekker track "$FOD_L" -o "$out_dir/p_inOrder.vtk" --seed "$test_data_dir/L_LGN.vtk" --seed_count 200 --seed_trials 10 --inOrder -p require_entry_A "$test_data_dir/L_V1.vtk" -p require_exit_A "$test_data_dir/L_V1.vtk" -v error
echo "--- Filtering the outputs with the same options should not remove any streamlines ---"
run_trekker filter "$out_dir/p_length.vtk" -o "$out_dir/p_length_out.vtk" --minlength 19 --maxlength 61 -v error
run_trekker filter "$out_dir/p_stopAtMax.vtk" -o "$out_dir/p_stopAtMax_out.vtk" --maxlength 21 -v error
python3 check_output.py samecount "$trekker" "$out_dir/p_length.vtk" "$out_dir/p_length_out.vtk"
python3 check_output.py samecount "$trekker" "$out_dir/p_stopAtMax.vtk" "$out_dir/p_stopAtMax_out.vtk"
python3 check_output.py count "$trekker" "$out_dir/p_skipSeed.vtk" 180 200
python3 check_output.py count "$trekker" "$out_dir/p_inOrder.vtk" 100 200
echo "--- Seeds are always rejected. The number of trials is limited, so filtering has to finish ---"
python3 check_output.py runs "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/noSeed_one.vtk" --seed "$test_data_dir/L_LGN.nii.gz" --discard_seed "$test_data_dir/L_LGN.nii.gz" --seed_trials 5 --oneSided
python3 check_output.py count "$trekker" "$out_dir/noSeed_one.vtk" 0
python3 check_output.py runs "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/noSeed_two.vtk" --seed "$test_data_dir/L_LGN.nii.gz" --discard_seed "$test_data_dir/L_LGN.nii.gz" --seed_trials 5
python3 check_output.py count "$trekker" "$out_dir/noSeed_two.vtk" 0
echo "--- Seeds between the two regions can not satisfy both rules, so some streamlines need another attempt ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/lines.tck" -o "$out_dir/st_1.tck" --seed_trials 1 --seed 5,0,0,4.9 --oneSided -p require_entry 3,0,0,0.6 -p require_entry 7,0,0,0.6
python3 check_output.py count "$trekker" "$out_dir/st_1.tck" 60 190
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/lines.tck" -o "$out_dir/st_50.tck" --seed_trials 50 --seed 5,0,0,4.9 --oneSided -p require_entry 3,0,0,0.6 -p require_entry 7,0,0,0.6
python3 check_output.py count "$trekker" "$out_dir/st_50.tck" 200
echo "--- Streamlines that stop at the maximum length don't have repeated points ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --seed 35,25,24,2 --seed_count 200 --maxlength 4 --stopAtMax -o "$out_dir/rep_track.tck"
python3 check_output.py count "$trekker" "$out_dir/rep_track.tck" 200
python3 check_output.py norepeats "$out_dir/rep_track.tck"
echo "--- Repeated points in the input do not enter regions that are far away ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/repeated.tck" -p discard_if_enters 500,500,500,1 -o "$out_dir/rep_far.tck"
python3 check_output.py count "$trekker" "$out_dir/rep_far.tck" 1
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/repeated.tck" -p require_entry 10,0,0,1 -o "$out_dir/rep_end.tck"
python3 check_output.py count "$trekker" "$out_dir/rep_end.tck" 1
echo "--- Streamlines do not stop at the part of a surface that is inside out ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/lines.tck" --seed 0.5,0,0,0.4 --seed_trials 100 --oneSided -p stop_after_entry "$out_dir/inputs/inside_out.vtk" -o "$out_dir/so_stop.tck"
python3 check_output.py count "$trekker" "$out_dir/so_stop.tck" 200
python3 check_output.py span "$out_dir/so_stop.tck" x 5.3 6.2
echo "--- All of them are kept when they are filtered again ---"
python3 check_output.py runs "$trekker" filter "$out_dir/so_stop.tck" --seed 0.5,0,0,0.4 --seed_trials 100 --oneSided -p stop_after_entry "$out_dir/inputs/inside_out.vtk" -o "$out_dir/so_again.tck"
python3 check_output.py count "$trekker" "$out_dir/so_again.tck" 200
python3 check_output.py span "$out_dir/so_again.tck" x 5.3 6.2
echo "--- Surfaces that are flipped with flipNormals are used as before ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/lines.tck" --seed 0.5,0,0,0.4 --seed_trials 100 --oneSided -p stop_after_entry "$out_dir/inputs/inside_out.vtk" flipNormals -o "$out_dir/so_flip.tck"
python3 check_output.py count "$trekker" "$out_dir/so_flip.tck" 200
python3 check_output.py span "$out_dir/so_flip.tck" x 2.3 3.2
echo "--- Ends are inside only if they are on the inner side of the surface ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/edge_in.tck" --seed 7,0.1,0.2,0.6 --seed_trials 100 -p require_end_inside_A "$out_dir/inputs/edge.vtk" -o "$out_dir/edge_end_in.tck"
python3 check_output.py count "$trekker" "$out_dir/edge_end_in.tck" 100
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/edge_out.tck" --seed 7,0.1,0.2,0.6 --seed_trials 100 -p require_end_inside_A "$out_dir/inputs/edge.vtk" -o "$out_dir/edge_end_out.tck"
python3 check_output.py count "$trekker" "$out_dir/edge_end_out.tck" 0
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/edge_in.tck" --seed 7,0.1,0.2,0.6 --seed_trials 100 -p discard_if_ends_inside "$out_dir/inputs/edge.vtk" -o "$out_dir/edge_not_end_in.tck"
python3 check_output.py count "$trekker" "$out_dir/edge_not_end_in.tck" 0
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/edge_out.tck" --seed 7,0.1,0.2,0.6 --seed_trials 100 -p discard_if_ends_inside "$out_dir/inputs/edge.vtk" -o "$out_dir/edge_not_end_out.tck"
python3 check_output.py count "$trekker" "$out_dir/edge_not_end_out.tck" 100


echo
echo
echo "=========="
echo "===Test 20: pathways: error messages for invalid rules and seeds"
echo "=========="
echo
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0,1e50
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" nan,-95,0,10
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0,inf
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -8,-95,0
python3 check_output.py fails "$trekker" filter "$test_data_dir/random_1K.vtk" -o "$out_dir/bad_rule.vtk" -p require_entry "$test_data_dir/L_V1.vtk" -1
python3 check_output.py fails "$trekker" track "$FOD_L" -o "$out_dir/bad_rule.vtk" --seed -27,-23,-3,1e50 --seed_count 10
python3 check_output.py missing "$out_dir/bad_rule.vtk"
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
python3 check_output.py message "Invalid sphere: -27,-23,-3,2mm" "$trekker" track "$FOD_L" -o "$out_dir/bad_message.vtk" --seed -27,-23,-3,2mm --seed_count 10
python3 check_output.py message "Invalid surface argument: 10mm" "$trekker" track "$FOD_L" -o "$out_dir/bad_message.vtk" --seed "$test_data_dir/L_V1.vtk" 10mm --seed_count 10
python3 check_output.py missing "$out_dir/bad_message.vtk"


echo
echo
echo "=========="
echo "===Test 21: prepHarp"
echo "=========="
echo
echo "--- aparc+aseg.mgz is missing ---"
python3 check_output.py message "aparc+aseg.mgz was not found" "$trekker" prepHarp "$out_dir/inputs" "$out_dir/ph_missing.vtk"
echo "--- Cortical surfaces are missing ---"
python3 check_output.py message "lh.pial was not found" "$trekker" prepHarp "$out_dir/inputs/fs" "$out_dir/ph_missing.vtk"
python3 check_output.py message "rh.aparc.annot was not found" "$trekker" prepHarp "$out_dir/inputs/fs" "$out_dir/ph_missing.vtk"
echo "--- Nothing is written ---"
python3 check_output.py missing "$out_dir/ph_missing.vtk"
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
python3 check_output.py message "only vtk is supported" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.nii.gz"
python3 check_output.py message "only nii/nii.gz are supported" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.vtk" --type image
python3 check_output.py message "can only be used with --type surface" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.nii.gz" --type image --faceArea 1
python3 check_output.py message "--level" "$trekker" prepHarp "$out_dir/inputs/fs_aseg" "$out_dir/ph_bad.nii.gz" --type image --level 3
python3 check_output.py missing "$out_dir/ph_bad.nii.gz"
python3 check_output.py missing "$out_dir/ph_bad.vtk"


echo
echo
echo "=========="
echo "===Test 22: harp"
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
echo "--- Surface and image, level 1 ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_L1.vtk" "$out_dir/hl_L1s.int64" --out_coarse_labels "$out_dir/hl_L1s.int32" --out_counts "$out_dir/hl_L1s.csv"
python3 check_output.py same "$out_dir/hl_L1s.int64" "$out_dir/inputs/harp_L1.int64"
python3 check_output.py same "$out_dir/hl_L1s.int32" "$out_dir/inputs/harp_L1_coarse.int32"
python3 check_output.py contains "$out_dir/hl_L1s.csv" "L1 plausible,8"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/harp_L1.nii.gz" "$out_dir/hl_L1i.int64" --out_coarse_labels "$out_dir/hl_L1i.int32"
python3 check_output.py same "$out_dir/hl_L1i.int64" "$out_dir/inputs/harp_L1.int64"
python3 check_output.py same "$out_dir/hl_L1i.int32" "$out_dir/inputs/harp_L1_coarse.int32"
echo "--- Image, level 2. The surface is checked above ---"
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
echo "--- Validation of HARP files ---"
echo "--- Missing file ---"
python3 check_output.py message "File does not exist" "$trekker" track "$FOD_R" --harp "$out_dir/inputs/no_such_harp.vtk" --seed_count 10 -o "$out_dir/xv_track.tck"
python3 check_output.py message "File does not exist" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/no_such_harp.vtk" -o "$out_dir/xv_filter.tck"
python3 check_output.py message "File does not exist" "$trekker" harp "$out_dir/inputs/harp.tck" "$out_dir/inputs/no_such_harp.vtk" "$out_dir/xv_harp.int64"
echo "--- No labels ---"
python3 check_output.py message "must have an integer field" "$trekker" track "$FOD_R" --harp "$test_data_dir/L_LGN.vtk" --seed_count 10 -o "$out_dir/xv_track.tck"
python3 check_output.py message "must have an integer field" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$test_data_dir/L_LGN.vtk" -o "$out_dir/xv_filter.tck"
python3 check_output.py message "must have an integer field" "$trekker" harp "$out_dir/inputs/harp.tck" "$test_data_dir/L_LGN.vtk" "$out_dir/xv_harp.int64"
echo "--- A region is not closed ---"
python3 check_output.py message "LN_WM is not closed" "$trekker" track "$FOD_R" --harp "$out_dir/inputs/harp_open.vtk" --seed_count 10 -o "$out_dir/xv_track.tck"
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
echo "===Test 23: filter --harp"
echo "=========="
echo
echo "--- Four streamlines can be cropped to end in the regions, with HARP labels 30100302, 400004, -4 and -13. The last two are implausible ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fh_keepall.tck" --harp_keep all
python3 check_output.py count "$trekker" "$out_dir/fh_keepall.tck" 4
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
echo "--- Streamlines are not cut down to their part in gray matter if they also have seeds elsewhere ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/seeds_short.tck" --harp "$out_dir/inputs/seeds.vtk" --intracortical --seed_trials 100 -o "$out_dir/sd_short.tck"
python3 check_output.py count "$trekker" "$out_dir/sd_short.tck" 200
python3 check_output.py runs "$trekker" filter "$out_dir/sd_short.tck" --minlength 25.9 -o "$out_dir/sd_whole.tck"
python3 check_output.py count "$trekker" "$out_dir/sd_whole.tck" 200
echo "--- Another seed is tried if the rules of HARP discard the streamline, 100 times by default ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/seeds_long.tck" --harp "$out_dir/inputs/seeds.vtk" --seed_trials 1 -o "$out_dir/sd_one.tck"
python3 check_output.py count "$trekker" "$out_dir/sd_one.tck" 1 199
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/seeds_long.tck" --harp "$out_dir/inputs/seeds.vtk" -o "$out_dir/sd_many.tck"
python3 check_output.py count "$trekker" "$out_dir/sd_many.tck" 200


echo
echo
echo "=========="
echo "===Test 24: track --harp"
echo "=========="
echo
echo "--- Some of the streamlines are implausible when all of them are kept ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_none.tck" --harp_keep all
python3 check_output.py count "$trekker" "$out_dir/th_none.tck" 200
python3 check_output.py runs "$trekker" harp "$out_dir/th_none.tck" "$out_dir/inputs/track_L2.vtk" "$out_dir/th_none.int64" --out_counts "$out_dir/th_none.csv"
python3 check_output.py contains "$out_dir/th_none.csv" "Breaks rule 2 (CSF),0"
echo "--- Only the plausible streamlines are kept, and seed_count is the number of these ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_harp.tck"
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
python3 check_output.py runs "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_trj2.tck" --harp_keep trj2
python3 check_output.py count "$trekker" "$out_dir/th_trj2.tck" 200
python3 check_output.py runs "$trekker" harp "$out_dir/th_trj2.tck" "$out_dir/inputs/track_L2.vtk" "$out_dir/th_trj2.int64" --out_counts "$out_dir/th_trj2.csv"
python3 check_output.py contains "$out_dir/th_trj2.csv" "-5,0,trj2,200"
echo "--- The segmentation can also be an image ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.nii.gz" --seed_count 200 -o "$out_dir/th_img.tck"
python3 check_output.py count "$trekker" "$out_dir/th_img.tck" 200
python3 check_output.py runs "$trekker" harp "$out_dir/th_img.tck" "$out_dir/inputs/track_L2.nii.gz" "$out_dir/th_img.int64" --out_counts "$out_dir/th_img.csv"
python3 check_output.py contains "$out_dir/th_img.csv" "201,201,LN_GM___LN_GM,200"
echo "--- Tracking within the gray matter ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_gm.tck" --intracortical
python3 check_output.py count "$trekker" "$out_dir/th_gm.tck" 200
python3 check_output.py contains "$out_dir/th_gm.json" 'intracortical": "ON"'
echo "--- Errors ---"
python3 check_output.py message "requires --harp" "$trekker" track "$FOD_R" --seed 35,25,24,2 --seed_count 200 -o "$out_dir/th_bad.tck" --harp_keep trj1
python3 check_output.py message "Unknown HARP class" "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_bad.tck" --harp_keep LN_GM-LN_GM,trj99
python3 check_output.py message "requires --harp" "$trekker" track "$FOD_R" --seed 35,25,24,2 --seed_count 200 -o "$out_dir/th_bad.tck" --intracortical
python3 check_output.py message "does not have this region: BG" "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_bad.tck" --cranial
python3 check_output.py message "does not have this region: SUB" "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.nii.gz" --seed_count 200 -o "$out_dir/th_bad.tck" --subcortical_deadend
python3 check_output.py message "does not have this region: ABN" "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/th_bad.tck" --abnormality_deadend
python3 check_output.py message "It must be created with prepHarp" "$trekker" track "$FOD_R" --harp "$out_dir/inputs/harp_otherField.vtk" --seed_count 200 -o "$out_dir/th_bad.tck"
python3 check_output.py missing "$out_dir/th_bad.tck"
echo "--- Streamlines are still plausible after they are saved and filtered ---"
echo "--- Streamlines end about 1 micrometer inside the regions, so points must be saved with enough precision ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/sp_trx.trx"
python3 check_output.py runs "$trekker" harp "$out_dir/sp_trx.trx" "$out_dir/inputs/track_L2.vtk" "$out_dir/sp_trx.int64" --out_counts "$out_dir/sp_trx.csv"
python3 check_output.py contains "$out_dir/sp_trx.csv" "L2 plausible,200"
python3 check_output.py runs "$trekker" filter "$out_dir/sp_trx.trx" -o "$out_dir/sp_trx_filtered.trx" --harp "$out_dir/inputs/track_L2.vtk" --seed_trials 50
python3 check_output.py count "$trekker" "$out_dir/sp_trx_filtered.trx" 190 200
python3 check_output.py runs "$trekker" filter "$out_dir/th_harp.tck" -o "$out_dir/sp_tck_filtered.tck" --harp "$out_dir/inputs/track_L2.vtk" --seed_trials 50
python3 check_output.py count "$trekker" "$out_dir/sp_tck_filtered.tck" 190 200
echo "--- --useFastInsideTest and --useCuda ---"
echo "--- The fast inside test works with surfaces ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/fi_harp.tck" --useFastInsideTest
python3 check_output.py count "$trekker" "$out_dir/fi_harp.tck" 200
echo "--- Streamlines are also plausible with the default test ---"
python3 check_output.py runs "$trekker" harp "$out_dir/fi_harp.tck" "$out_dir/inputs/track_L2.vtk" "$out_dir/fi_harp.int64" --out_counts "$out_dir/fi_harp.csv"
python3 check_output.py contains "$out_dir/fi_harp.csv" "L2 plausible,200"
echo "--- The harp command gives the same labels with both tests, also for implausible streamlines ---"
python3 check_output.py runs "$trekker" harp "$out_dir/th_none.tck" "$out_dir/inputs/track_L2.vtk" "$out_dir/fi_none.int64" --useFastInsideTest
python3 check_output.py same "$out_dir/th_none.int64" "$out_dir/fi_none.int64"
echo "--- The filter command gives the same streamlines with both tests. One thread is used to keep their order ---"
python3 check_output.py runs "$trekker" filter "$out_dir/th_none.tck" -o "$out_dir/fi_default.tck" -p discard_if_enters "$out_dir/inputs/track_L2.vtk" harp,502 -n 1
python3 check_output.py runs "$trekker" filter "$out_dir/th_none.tck" -o "$out_dir/fi_fast.tck" -p discard_if_enters "$out_dir/inputs/track_L2.vtk" harp,502 -n 1 --useFastInsideTest
python3 check_output.py count "$trekker" "$out_dir/fi_fast.tck" 1 199
python3 check_output.py same "$out_dir/fi_default.tck" "$out_dir/fi_fast.tck"
python3 check_output.py runs "$trekker" filter "$out_dir/fi_harp.tck" -o "$out_dir/fi_filter.tck" --harp "$out_dir/inputs/track_L2.vtk" --seed_trials 50 --useFastInsideTest
python3 check_output.py count "$trekker" "$out_dir/fi_filter.tck" 190 200
echo "--- Tracking on the GPU. The same checks are used, or there is an error message if this is not possible ---"
python3 check_output.py finishes "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/gpu_harp.tck" --useCuda
if [ -f "$out_dir/gpu_harp.tck" ]; then
    python3 check_output.py count "$trekker" "$out_dir/gpu_harp.tck" 200
    python3 check_output.py runs "$trekker" harp "$out_dir/gpu_harp.tck" "$out_dir/inputs/track_L2.vtk" "$out_dir/gpu_harp.int64" --out_counts "$out_dir/gpu_harp.csv"
    python3 check_output.py contains "$out_dir/gpu_harp.csv" "L2 plausible,200"
else
    python3 check_output.py message "CUDA can't be used" "$trekker" track "$FOD_R" --harp "$out_dir/inputs/track_L2.vtk" --seed_count 200 -o "$out_dir/gpu_harp.tck" --useCuda
    python3 check_output.py missing "$out_dir/gpu_harp.tck"
fi


echo
echo
echo "=========="
echo "===Test 25: report"
echo "=========="
echo
echo "--- Without other inputs, but tracking details are next to the tractogram ---"
python3 check_output.py runs "$trekker" report "$out_dir/at_max.tck" "$out_dir/report.html" --out_metrics "$out_dir/report.json"
python3 check_output.py report "$out_dir/report.html" "$out_dir/report.json"
python3 check_output.py contains "$out_dir/report.json" "Trekker-v"
python3 check_output.py value "$out_dir/report.json" length/all/count 150
python3 check_output.py value "$out_dir/report.json" length/all/longest 9.9 10.1
python3 check_output.py contains "$out_dir/report.html" "Reached max length"
echo "--- HARP. Counts are the same as those of the harp command, and there are 5 plausible streamlines. ---"
python3 check_output.py runs "$trekker" harp "$out_dir/inputs/harp_shifted.tck" "$out_dir/inputs/harp_L2.vtk" "$out_dir/report.int64" --out_counts "$out_dir/report.csv"
python3 check_output.py runs "$trekker" report "$out_dir/inputs/harp_shifted.tck" "$out_dir/report_harp.html" --harp "$out_dir/inputs/harp_L2.vtk" --cortex "$out_dir/inputs/harp_L2.vtk" --out_metrics "$out_dir/report_harp.json"
python3 check_output.py report "$out_dir/report_harp.html" "$out_dir/report_harp.json"
python3 check_output.py reportcounts "$out_dir/report_harp.json" "$out_dir/report.csv"
python3 check_output.py value "$out_dir/report_harp.json" length/plausible/count 5
python3 check_output.py value "$out_dir/report_harp.json" length/implausible/count 6
echo "--- Values on surfaces are the same as those of the track2surf command. Subcortex is from the HARP surface. ---"
python3 check_output.py runs "$trekker" track2surf "$out_dir/inputs/harp_shifted.tck" "$out_dir/inputs/harp_L2.vtk" "$out_dir/report_surf.vtk" count --feature streamlineCount
python3 check_output.py reportcrossings "$out_dir/report_harp.json" cortex "$out_dir/report_surf.vtk"
python3 check_output.py value "$out_dir/report_harp.json" surfaces/subcortex/triangles 24
python3 check_output.py value "$out_dir/report_harp.json" surfaces/subcortex/left/crossings 1
echo "--- HARP image and the fast inside test ---"
python3 check_output.py runs "$trekker" report "$out_dir/inputs/harp_shifted.tck" "$out_dir/report_img.html" --harp "$out_dir/inputs/harp_L2.nii.gz" --out_metrics "$out_dir/report_img.json"
python3 check_output.py report "$out_dir/report_img.html" "$out_dir/report_img.json"
python3 check_output.py runs "$trekker" report "$out_dir/inputs/harp_shifted.tck" "$out_dir/report_fast.html" --harp "$out_dir/inputs/harp_L2.vtk" --cortex "$out_dir/inputs/harp_L2.vtk" --useFastInsideTest --out_metrics "$out_dir/report_fast.json"
python3 check_output.py same "$out_dir/report_fast.json" "$out_dir/report_harp.json"
echo "--- Errors ---"
python3 check_output.py message "must be an .html file" "$trekker" report "$out_dir/at_max.tck" "$out_dir/report_bad.txt"
python3 check_output.py message "already exists" "$trekker" report "$out_dir/at_max.tck" "$out_dir/report.html"
python3 check_output.py message "Can't read the surface" "$trekker" report "$out_dir/at_max.tck" "$out_dir/report_bad.html" --cortex "$out_dir/inputs/harp.tck"
python3 check_output.py missing "$out_dir/report_bad.html"
echo "--- track --report and filter --report ---"
echo "--- Reports have the same measurements as those of the report command, and the counts of the commands ---"
python3 check_output.py runs "$trekker" track "$FOD_R" --seed 35,25,24,2 --seed_count 100 --minlength 20 -o "$out_dir/tr.tck" --report
python3 check_output.py runs "$trekker" report "$out_dir/tr.tck" "$out_dir/tr2.html" --out_metrics "$out_dir/tr2.json"
python3 check_output.py report "$out_dir/tr.html" "$out_dir/tr2.json"
python3 check_output.py reportdetails "$out_dir/tr.html" "Summary/Success" 100
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fr.tck" --report
python3 check_output.py runs "$trekker" report "$out_dir/fr.tck" "$out_dir/fr2.html" --harp "$out_dir/inputs/harp_L2.vtk" --out_metrics "$out_dir/fr2.json"
python3 check_output.py report "$out_dir/fr.html" "$out_dir/fr2.json"
python3 check_output.py reportdetails "$out_dir/fr.html" "Summary/Success" 2
python3 check_output.py reportdetails "$out_dir/fr.html" "Summary/Discard" 9
python3 check_output.py reportdetails "$out_dir/fr.html" "HARP discard report/Rule 13 (trj10)" 1
python3 check_output.py missing "$out_dir/fr.json"
echo "--- Existing reports are found before the output is written ---"
python3 check_output.py message "already exists" "$trekker" filter "$out_dir/inputs/harp.tck" --harp "$out_dir/inputs/harp_L2.vtk" -o "$out_dir/fr.vtk" --report
python3 check_output.py missing "$out_dir/fr.vtk"
python3 check_output.py message "already exists" "$trekker" track "$FOD_R" --seed 35,25,24,2 --seed_count 100 -o "$out_dir/tr.vtk" --report
python3 check_output.py missing "$out_dir/tr.vtk"
echo "--- There is no report if there are no streamlines, and the old one is deleted ---"
python3 check_output.py runs "$trekker" filter "$out_dir/inputs/harp.tck" --minlength 10000 -o "$out_dir/fr.tck" --report --force
python3 check_output.py missing "$out_dir/fr.html"


echo
echo
echo "=========="
echo "===Test 26: autoencoder"
echo "=========="
echo
if ${trekker} --help | grep -q autoencoder; then
  run_trekker autoencoder modelTest "$out_dir/trx_100.trx" --model "$test_data_dir/models/SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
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
echo "===Completed tests"
echo "=========="
echo

# Exit code of the script is 1 if there are failed checks
python3 check_output.py summary
