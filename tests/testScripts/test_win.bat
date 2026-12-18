@echo off
setlocal enabledelayedexpansion

@REM Get the directory of the current batch file
set "batchDir=%~dp0"

@REM --- Configuration ---
set "test_data_dir=%batchDir%..\testData"
set "results_dir=%batchDir%testResults"

@REM Input files
set "fod_image=%test_data_dir%\FOD.nii.gz"
set "wbt_tractogram=%test_data_dir%\WBT.vtk"
set "l_lgn_img=%test_data_dir%\L_LGN.nii.gz"
set "l_lgn_surf=%test_data_dir%\L_LGN.vtk"
set "l_v1_img=%test_data_dir%\L_V1.nii.gz"
set "l_v1_surf=%test_data_dir%\L_V1.vtk"

@REM Output files
set "out_track2img=%results_dir%\track2img.nii.gz"
set "out_track2surf=%results_dir%\track2surf.vtk"
set "out_track=%results_dir%\track.vtk"
set "out_filter_1_img=%results_dir%\filter_1_img.vtk"
set "out_filter_1_surf=%results_dir%\filter_1_surf.vtk"
set "out_filter_2_img=%results_dir%\filter_2_img.vtk"
set "out_filter_2_surf=%results_dir%\filter_2_img.vtk"
set "out_purifibre=%results_dir%\purifibre.vtk"

@REM TRX output files
set "out_wbt_trx=%results_dir%\wbt.trx"
set "out_wbt_100_trx=%results_dir%\wbt_100.trx"
set "out_wbt_colored_trx=%results_dir%\wbt_colored.trx"
set "out_wbt_colored_50_trx=%results_dir%\wbt_colored_50.trx"
set "out_wbt_field_trx=%results_dir%\wbt_field.trx"
set "out_wbt_field_50_trx=%results_dir%\wbt_field_50.trx"
set "out_weights_bin=%results_dir%\weights.bin"
set "out_weights_csv=%results_dir%\weights.csv"

@REM --- Main Script ---

@REM Create results directory if it doesn't exist
if not exist "%results_dir%" mkdir "%results_dir%"

echo "=========="
echo "===Test 1: Display Trekker help"
echo "=========="
echo.
call "%batchDir%trekker_win.exe"
echo.

echo "=========="
echo "===Test 2: Display info help"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" info
echo.

echo "=========="
echo "===Test 3: Display dMRI recon help"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" dMRI recon
echo.

echo "=========="
echo "===Test 4: Display FOD image info"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" info "%fod_image%"
echo.

echo "=========="
echo "===Test 5: Display WBT tractogram info"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" info "%wbt_tractogram%"
echo.

echo "=========="
echo "===Test 6: track2img"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track2img -f "%wbt_tractogram%" "%out_track2img%" -v quiet
call test_win_disp_file_info.bat "%out_track2img%"
echo.

echo "=========="
echo "===Test 7: track"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track -f "%fod_image%" ^
  --seed "%l_lgn_surf%" ^
  --seed_trials 100 ^
  --seed_count 1000 ^
  --pathway stop_before_exit_A "%l_lgn_surf%" ^
  --pathway require_entry_B "%l_v1_surf%" ^
  --pathway stop_before_exit_B "%l_v1_surf%" ^
  --maxlength 120 ^
  --output "%out_track%" ^
  --verbose quiet
call test_win_disp_file_info.bat "%out_track%"
echo.

echo "=========="
echo "===Test 8: seedless filter with images"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter -f "%wbt_tractogram%" ^
  --pathway require_entry "%l_lgn_img%" ^
  --pathway require_entry "%l_v1_img%" ^
  --maxlength 120 ^
  --output "%out_filter_1_img%" ^
  --verbose quiet
call test_win_disp_file_info.bat "%out_filter_1_img%"
echo.

echo "=========="
echo "===Test 9: seedless filter with surfaces"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter -f "%wbt_tractogram%" ^
  --pathway require_entry "%l_lgn_surf%" ^
  --pathway require_entry "%l_v1_surf%" ^
  --maxlength 120 ^
  --output "%out_filter_1_surf%" ^
  --verbose quiet
call test_win_disp_file_info.bat "%out_filter_1_surf%"
echo.

echo "=========="
echo "===Test 10: seeded filter with images"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter -f "%wbt_tractogram%" ^
  --seed "%l_lgn_img%" ^
  --seed_trials 100 ^
  --pathway stop_before_exit_A "%l_lgn_img%" ^
  --pathway require_entry_B "%l_v1_img%" ^
  --pathway stop_before_exit_B "%l_v1_img%" ^
  --maxlength 120 ^
  --output "%out_filter_2_img%" ^
  --verbose quiet
call test_win_disp_file_info.bat "%out_filter_2_img%"
echo.

echo "=========="
echo "===Test 11: seeded filter with surfaces"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter -f "%wbt_tractogram%" ^
  --seed "%l_lgn_surf%" ^
  --seed_trials 100 ^
  --pathway stop_before_exit_A "%l_lgn_surf%" ^
  --pathway require_entry_B "%l_v1_surf%" ^
  --pathway stop_before_exit_B "%l_v1_surf%" ^
  --maxlength 120 ^
  --output "%out_filter_2_surf%" ^
  --verbose quiet
call test_win_disp_file_info.bat "%out_filter_2_surf%"
echo.

echo "=========="
echo "===Test 12: track2surf"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track2surf -f "%out_filter_2_surf%" "%l_v1_surf%" "%out_track2surf%" dens --feature streamlineDensity -v quiet
call test_win_disp_file_info.bat "%out_track2surf%"
echo.


echo "=========="
echo "===Test 13: purifibre"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" purifibre -f -p 10 "%out_filter_1_surf%" "%out_purifibre%" -v quiet
call test_win_disp_file_info.bat "%out_purifibre%"
echo.


echo "=========="
echo "===Test 14: Convert WBT.vtk to TRX format"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" convert -f "%wbt_tractogram%" "%out_wbt_trx%" -v quiet
call test_win_disp_file_info.bat "%out_wbt_trx%"
echo.

echo "=========="
echo "===Test 15: Select a 100-streamline subset (TRX -> TRX)"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" select -f "%out_wbt_trx%" "%out_wbt_100_trx%" --ordered 1 100 -v quiet
call test_win_disp_file_info.bat "%out_wbt_100_trx%"
echo.

echo "=========="
echo "===Test 16: Display TRX file info (should show format and streamline count)"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" info "%out_wbt_100_trx%"
echo.

echo "=========="
echo "===Test 17: Add color to TRX (DPV field; exercises SIGSEGV fix)"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" addColor -f "%out_wbt_100_trx%" "%out_wbt_colored_trx%" -v quiet
call test_win_disp_file_info.bat "%out_wbt_colored_trx%"
echo.
echo --- TRX info after addColor (should show RGB DPV field) ---
call "%batchDir%trekker_win.exe" info "%out_wbt_colored_trx%"
echo.

echo "=========="
echo "===Test 18: Select TRX -> TRX with DPV field (verify field is forwarded)"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" select -f "%out_wbt_colored_trx%" "%out_wbt_colored_50_trx%" --ordered 1 50 -v quiet
call test_win_disp_file_info.bat "%out_wbt_colored_50_trx%"
echo.
echo --- TRX info after select (RGB DPV field should still be present) ---
call "%batchDir%trekker_win.exe" info "%out_wbt_colored_50_trx%"
echo.

echo "=========="
echo "===Test 19: Import a DPS weight field into TRX"
echo "=========="
echo.
python -c "import struct; f=open(r'%out_weights_bin%','wb'); [f.write(struct.pack('f', i*0.01+1.0)) for i in range(100)]; f.close(); print('Created 100 float32 weights')"
copy /Y "%out_wbt_100_trx%" "%out_wbt_field_trx%" >nul
call "%batchDir%trekker_win.exe" fieldImport "%out_wbt_field_trx%" "%out_weights_bin%" STREAMLINE float 1 weight -v quiet
echo.
echo --- TRX info after fieldImport (should show 'weight' DPS field) ---
call "%batchDir%trekker_win.exe" info "%out_wbt_field_trx%"
echo.

echo "=========="
echo "===Test 20: Select TRX -> TRX with DPS field (verify DPS is forwarded)"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" select -f "%out_wbt_field_trx%" "%out_wbt_field_50_trx%" --ordered 1 50 -v quiet
call test_win_disp_file_info.bat "%out_wbt_field_50_trx%"
echo.
echo --- TRX info after select (weight DPS field should still be present) ---
call "%batchDir%trekker_win.exe" info "%out_wbt_field_50_trx%"
echo.

echo "=========="
echo "===Test 21: Export DPS field from TRX"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" fieldExport -f "%out_wbt_field_50_trx%" "%out_weights_csv%" --fields weight -v quiet
if exist "%out_weights_csv%" (
    for /f "tokens=3" %%i in ('find /c /v "" "%out_weights_csv%"') do set line_count=%%i
    echo Exported weight CSV line count: !line_count! (expected 51: 1 header + 50 values)
) else (
    echo ERROR: %out_weights_csv% was not created
)
echo.

echo "=========="
echo "===Test 22: Remove DPS field from TRX"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" fieldRemove "%out_wbt_field_trx%" weight -v quiet
echo.
echo --- TRX info after fieldRemove (weight DPS field should be gone) ---
call "%batchDir%trekker_win.exe" info "%out_wbt_field_trx%"
echo.


echo "=========="
echo "===Test 23: Surface convert (vtk -> gii -> vtk)"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" convert -f "%l_lgn_surf%" "%results_dir%\surf_LGN.gii" -v quiet
call "%batchDir%trekker_win.exe" convert -f "%results_dir%\surf_LGN.gii" "%results_dir%\surf_LGN.vtk" -v quiet
call test_win_disp_file_info.bat "%results_dir%\surf_LGN.gii"
call test_win_disp_file_info.bat "%results_dir%\surf_LGN.vtk"
echo.

echo "=========="
echo "===Test 24: Surface merge, diff, and splitConnectedComponents (one file for each component of the merged mesh)"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" merge -f "%results_dir%\surf_merged.vtk" --include "%l_lgn_surf%" "%l_v1_surf%" -v quiet
call "%batchDir%trekker_win.exe" diff -f "%results_dir%\surf_merged.vtk" "%l_lgn_surf%" --out_diff "%results_dir%\surf_diff.vtk" -v quiet
call "%batchDir%trekker_win.exe" surface splitConnectedComponents -f "%results_dir%\surf_merged.vtk" "%results_dir%\surf_component" -v quiet
call test_win_disp_file_info.bat "%results_dir%\surf_merged.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_diff.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_component_1.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_component_2.vtk"
echo.

echo "=========="
echo "===Test 25: Surface remesh, smooth, and repair"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" surface remesh -f "%l_v1_surf%" "%results_dir%\surf_remesh.vtk" --vertexCount 1000 -v quiet
call "%batchDir%trekker_win.exe" surface smooth -f "%results_dir%\surf_remesh.vtk" "%results_dir%\surf_smooth.vtk" -i 5 -v quiet
call "%batchDir%trekker_win.exe" surface repair -f "%l_v1_surf%" "%results_dir%\surf_repair.vtk" --singleClosed -v quiet
call test_win_disp_file_info.bat "%results_dir%\surf_remesh.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_smooth.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_repair.vtk"
echo.

echo "=========="
echo "===Test 26: Surface inflate, shiftVerticesBetweenSurfaces, flipNorm, and replaceVertices"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" surface inflate -f "%l_lgn_surf%" "%results_dir%\surf_inflate.vtk" -i 1 -v quiet
call "%batchDir%trekker_win.exe" surface shiftVerticesBetweenSurfaces -f "%l_lgn_surf%" "%results_dir%\surf_inflate.vtk" "%results_dir%\surf_shift.vtk" -s 0.5 -v quiet
call "%batchDir%trekker_win.exe" surface flipNorm -f "%l_lgn_surf%" "%results_dir%\surf_flip.vtk" -v quiet
call "%batchDir%trekker_win.exe" surface replaceVertices -f "%results_dir%\surf_flip.vtk" "%results_dir%\surf_inflate.vtk" -v quiet
call test_win_disp_file_info.bat "%results_dir%\surf_inflate.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_shift.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_flip.vtk"
echo.

echo "=========="
echo "===Test 27: Surface splitWithPlane"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" surface splitWithPlane -f "%l_lgn_surf%" "%results_dir%\surf_front.vtk" "%results_dir%\surf_behind.vtk" --point -23 -22 -5 --normal 0 0 1 -v quiet
call test_win_disp_file_info.bat "%results_dir%\surf_front.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_behind.vtk"
echo.

echo "=========="
echo "===Test 28: Surface curvature, fieldExport, fieldImport, fieldRemove, selectVertices, and removeVertices"
echo "=========="
echo.
copy /Y "%l_lgn_surf%" "%results_dir%\surf_fields.vtk" >nul
call "%batchDir%trekker_win.exe" surface curvature "%results_dir%\surf_fields.vtk" cur -v quiet
call "%batchDir%trekker_win.exe" fieldExport -f "%results_dir%\surf_fields.vtk" "%results_dir%\surf_cur_H.txt" --fields cur_H --skipFieldNames -v quiet
call "%batchDir%trekker_win.exe" fieldImport "%results_dir%\surf_fields.vtk" "%results_dir%\surf_cur_H.txt" VERTEX float 1 imported --isASCII -v quiet
call "%batchDir%trekker_win.exe" fieldRemove "%results_dir%\surf_fields.vtk" cur_K -v quiet
call "%batchDir%trekker_win.exe" surface selectVertices -f "%results_dir%\surf_fields.vtk" "%results_dir%\surf_select.vtk" --field imported --range 0.18 1000 -v quiet
call "%batchDir%trekker_win.exe" surface removeVertices -f "%results_dir%\surf_fields.vtk" "%results_dir%\surf_remove.vtk" --field imported --range 0.18 1000 -v quiet
echo.
echo --- The following should give an error because the cur_K field was removed ---
call "%batchDir%trekker_win.exe" fieldExport -f "%results_dir%\surf_fields.vtk" "%results_dir%\surf_cur_K.txt" --fields cur_K
call test_win_disp_file_info.bat "%results_dir%\surf_select.vtk"
call test_win_disp_file_info.bat "%results_dir%\surf_remove.vtk"
echo.

echo "=========="
echo "===Test 29: Surface map2image"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" surface map2image -f "%l_lgn_surf%" "%results_dir%\surf_mask.nii.gz" --mode mask -v quiet
call "%batchDir%trekker_win.exe" surface map2image -f "%l_lgn_surf%" "%results_dir%\surf_pvf.nii.gz" --mode pvf --voxDim 0.5 -v quiet
call test_win_disp_file_info.bat "%results_dir%\surf_mask.nii.gz"
call test_win_disp_file_info.bat "%results_dir%\surf_pvf.nii.gz"
echo.

echo "=========="
echo "===Test 30: Surface calcFiberFlux (flux values should be between 0 and 1, so all 402 vertices should be selected)"
echo "=========="
echo.
copy /Y "%l_lgn_surf%" "%results_dir%\surf_flux.vtk" >nul
call "%batchDir%trekker_win.exe" surface calcFiberFlux "%results_dir%\surf_flux.vtk" "%fod_image%" flux -v quiet
call "%batchDir%trekker_win.exe" surface selectVertices -f "%results_dir%\surf_flux.vtk" "%results_dir%\surf_flux_select.vtk" --field vertex_flux --range 0 1 -v quiet
call test_win_disp_file_info.bat "%results_dir%\surf_flux_select.vtk"
echo.

echo "=========="
echo "===Test 31: Display help of all commands (there should be one usage line for each command)"
echo "=========="
echo.
for %%c in (addColor convert diff dMRI fieldExport fieldImport fieldRemove filter harp img2track info merge prepSuperpeaks prepXact purifibre resample select surface track track2img track2surf transform) do (
    call "%batchDir%trekker_win.exe" %%c | findstr "Usage:"
)
echo.

@REM Outputs of the following tests are written in an empty folder, so that existing files don't affect the checks
@REM Each check prints either PASSED or FAILED
set "out_dir=%results_dir%\checked"
if exist "%out_dir%" rmdir /s /q "%out_dir%"
mkdir "%out_dir%"
python "%batchDir%make_test_inputs.py" "%test_data_dir%" "%out_dir%\inputs"

echo "=========="
echo "===Test 32: Tractogram conversion between all file formats"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\conv.tck" -v error
call "%batchDir%trekker_win.exe" convert "%out_dir%\conv.tck" "%out_dir%\conv.trk" --reference "%test_data_dir%\FOD.nii.gz" -v error
call "%batchDir%trekker_win.exe" convert "%out_dir%\conv.trk" "%out_dir%\conv_trk.vtk" --reference "%test_data_dir%\FOD.nii.gz" -v error
call "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\conv_ascii.vtk" --ascii -v error
call "%batchDir%trekker_win.exe" convert "%out_dir%\conv_ascii.vtk" "%out_dir%\conv_binary.vtk" -v error
call "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\conv.trx" --dtype float32 --reference "%test_data_dir%\FOD.nii.gz" -v error
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\conv.tck" 155729
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\conv.trk" 155729
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\conv_trk.vtk" 155729
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\conv_ascii.vtk" 155729
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\conv_binary.vtk" 155729
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\conv.trx" 155729
echo --- The following should display a message about the missing reference image ---
call "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\conv_noref.trk" -v error
python "%batchDir%check_output.py" missing "%out_dir%\conv_noref.trk"
echo.

echo "=========="
echo "===Test 33: Existing files are not overwritten without --force"
echo "=========="
echo.
copy /Y "%test_data_dir%\random_1K.vtk" "%out_dir%\keep.vtk" >nul
echo --- The following two commands should give an error ---
call "%batchDir%trekker_win.exe" convert "%out_dir%\conv.tck" "%out_dir%\keep.vtk" -v error
python "%batchDir%check_output.py" same "%test_data_dir%\random_1K.vtk" "%out_dir%\keep.vtk"
call "%batchDir%trekker_win.exe" diff "%test_data_dir%\random_1K.vtk" "%out_dir%\conv.tck" --out_diff "%out_dir%\keep.vtk" -v error
python "%batchDir%check_output.py" same "%test_data_dir%\random_1K.vtk" "%out_dir%\keep.vtk"
call "%batchDir%trekker_win.exe" convert "%out_dir%\conv.tck" "%out_dir%\keep.vtk" --force -v error
python "%batchDir%check_output.py" exists "%out_dir%\keep.vtk"
echo.

echo "=========="
echo "===Test 34: select with --selection, --label, --random, and --ordered"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\sel_mask.vtk" --selection "%out_dir%\inputs\selection.uint8" -v error
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\sel_label.vtk" --label "%out_dir%\inputs\labels.uint16,3,7" -v error
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\sel_random.vtk" --random 100 -v error
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\sel_first.vtk" --ordered 1 400 -v error
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\sel_last.vtk" --ordered 401 1000 -v error
call "%batchDir%trekker_win.exe" select "%out_dir%\conv.trx" "%out_dir%\sel_mask.trx" --selection "%out_dir%\inputs\selection.uint8" -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\sel_mask.vtk" 250
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\sel_label.vtk" 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\sel_random.vtk" 100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\sel_first.vtk" 400
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\sel_last.vtk" 600
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\sel_mask.trx" 42371
echo.

echo "=========="
echo "===Test 35: merge, with a wildcard, --exclude, and .trx input"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" convert "%out_dir%\sel_first.vtk" "%out_dir%\sel_first.trx" -v error
call "%batchDir%trekker_win.exe" merge "%out_dir%\merge.vtk" --include "%out_dir%\sel_first.vtk" "%out_dir%\sel_last.vtk" -v error
call "%batchDir%trekker_win.exe" merge "%out_dir%\merge_wildcard.vtk" --include "%out_dir%\sel_*.vtk" --exclude "%out_dir%\sel_mask.vtk" "%out_dir%\sel_label.vtk" "%out_dir%\sel_random.vtk" -v error
call "%batchDir%trekker_win.exe" merge "%out_dir%\merge_trx.vtk" --include "%out_dir%\sel_first.trx" "%out_dir%\sel_last.vtk" -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\merge.vtk" 1000
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\merge_wildcard.vtk" 1000
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\merge_trx.vtk" 1000
echo.

echo "=========="
echo "===Test 36: diff"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" diff "%test_data_dir%\random_1K.vtk" "%out_dir%\sel_first.vtk" --out_diff "%out_dir%\diff_different.vtk" --out_same "%out_dir%\diff_same.vtk" -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\diff_different.vtk" 600
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\diff_same.vtk" 400
echo.

echo "=========="
echo "===Test 37: resample with --stepSize and --stepCount"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" resample "%test_data_dir%\random_1K.vtk" "%out_dir%\resample_size.vtk" --stepSize 1 -v error
call "%batchDir%trekker_win.exe" resample "%test_data_dir%\random_1K.vtk" "%out_dir%\resample_count.vtk" --stepCount 20 -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\resample_size.vtk" 1000
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\resample_size.vtk" 145000 146500
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\resample_count.vtk" 20000
echo.

echo "=========="
echo "===Test 38: transform and its inverse"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" transform "%test_data_dir%\random_1K.vtk" "%out_dir%\inputs\transform.txt" "%out_dir%\transform_txt.vtk" -v error
call "%batchDir%trekker_win.exe" transform "%test_data_dir%\random_1K.vtk" "%out_dir%\inputs\transform.mat" "%out_dir%\transform_mat.vtk" -v error
call "%batchDir%trekker_win.exe" transform "%out_dir%\transform_txt.vtk" "%out_dir%\inputs\transform.txt" "%out_dir%\transform_back.vtk" --invert -v error
call "%batchDir%trekker_win.exe" diff "%out_dir%\transform_back.vtk" "%test_data_dir%\random_1K.vtk" --out_same "%out_dir%\transform_back_same.vtk" -v error
call "%batchDir%trekker_win.exe" diff "%out_dir%\transform_txt.vtk" "%test_data_dir%\random_1K.vtk" --out_same "%out_dir%\transform_txt_same.vtk" -v error
python "%batchDir%check_output.py" same "%out_dir%\transform_txt.vtk" "%out_dir%\transform_mat.vtk"
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\transform_back_same.vtk" 1000
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\transform_txt_same.vtk" 0
echo --- The following should give an error because .trk output is not supported. It should not crash. ---
call "%batchDir%trekker_win.exe" transform "%test_data_dir%\random_1K.vtk" "%out_dir%\inputs\transform.txt" "%out_dir%\transform.trk" -v error
python "%batchDir%check_output.py" missing "%out_dir%\transform.trk"
echo.

echo "=========="
echo "===Test 39: Streamline and point fields of .vtk tractograms"
echo "=========="
echo.
copy /Y "%test_data_dir%\random_1K.vtk" "%out_dir%\fields.vtk" >nul
call "%batchDir%trekker_win.exe" fieldImport "%out_dir%\fields.vtk" "%out_dir%\inputs\ids.int" STREAMLINE int 1 id -v error
call "%batchDir%trekker_win.exe" fieldImport "%out_dir%\fields.vtk" "%out_dir%\inputs\weights_2.float" STREAMLINE float 1 weight -v error
call "%batchDir%trekker_win.exe" fieldImport "%out_dir%\fields.vtk" "%out_dir%\inputs\point_ids.int" POINT int 1 pointId -v error
call "%batchDir%trekker_win.exe" fieldExport "%out_dir%\fields.vtk" "%out_dir%\fields_streamline.csv" --fields id,weight -v error
call "%batchDir%trekker_win.exe" fieldExport "%out_dir%\fields.vtk" "%out_dir%\fields_point.csv" --fields pointId --skipFieldNames -v error
call "%batchDir%trekker_win.exe" select "%out_dir%\fields.vtk" "%out_dir%\fields_select.vtk" --ordered 1 10 -v error
python "%batchDir%check_output.py" field "%batchDir%trekker_win.exe" "%out_dir%\fields.vtk" id
python "%batchDir%check_output.py" field "%batchDir%trekker_win.exe" "%out_dir%\fields.vtk" weight
python "%batchDir%check_output.py" field "%batchDir%trekker_win.exe" "%out_dir%\fields.vtk" pointId
python "%batchDir%check_output.py" lines "%out_dir%\fields_streamline.csv" 1001
python "%batchDir%check_output.py" lines "%out_dir%\fields_point.csv" 155729
python "%batchDir%check_output.py" field "%batchDir%trekker_win.exe" "%out_dir%\fields_select.vtk" id
call "%batchDir%trekker_win.exe" fieldRemove "%out_dir%\fields.vtk" weight -v error
python "%batchDir%check_output.py" nofield "%batchDir%trekker_win.exe" "%out_dir%\fields.vtk" weight
python "%batchDir%check_output.py" field "%batchDir%trekker_win.exe" "%out_dir%\fields.vtk" id
echo --- Importing the same values from a text file should give the same field ---
copy /Y "%test_data_dir%\random_1K.vtk" "%out_dir%\fields_ascii.vtk" >nul
call "%batchDir%trekker_win.exe" fieldImport "%out_dir%\fields_ascii.vtk" "%out_dir%\inputs\ids.txt" STREAMLINE int 1 id --isASCII -v error
call "%batchDir%trekker_win.exe" fieldExport "%out_dir%\fields.vtk" "%out_dir%\fields_id.csv" --fields id -v error
call "%batchDir%trekker_win.exe" fieldExport "%out_dir%\fields_ascii.vtk" "%out_dir%\fields_ascii_id.csv" --fields id -v error
python "%batchDir%check_output.py" same "%out_dir%\fields_id.csv" "%out_dir%\fields_ascii_id.csv"
call "%batchDir%trekker_win.exe" addColor "%test_data_dir%\random_1K.vtk" "%out_dir%\color.vtk" -v error
call "%batchDir%trekker_win.exe" fieldExport "%out_dir%\color.vtk" "%out_dir%\color.csv" --fields RGB -v error
python "%batchDir%check_output.py" field "%batchDir%trekker_win.exe" "%out_dir%\color.vtk" RGB
python "%batchDir%check_output.py" lines "%out_dir%\color.csv" 155730
echo.

echo "=========="
echo "===Test 40: track2img with different features, output spaces, and masks"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_count.nii.gz" --feature streamlineCount -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_length.nii.gz" --feature segmentLength -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_length_weighted.nii.gz" --feature segmentLength --weights "%out_dir%\inputs\weights_2.float" -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_DEC.nii.gz" --feature DEC_segmentLength -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_DEC_weighted.nii.gz" --weights "%out_dir%\inputs\weights_2.float" -v error
echo --- The following should give an error, because weights can't be used with streamline counts ---
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_count_weighted.nii.gz" --feature streamlineCount --weights "%out_dir%\inputs\weights_2.float" -v error
python "%batchDir%check_output.py" missing "%out_dir%\img_count_weighted.nii.gz"
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_template.nii.gz" --feature segmentLength --template "%test_data_dir%\L_LGN.nii.gz" --templateUpsample 2 -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_bbox.nii.gz" --feature segmentLength --bbox -10 10 -10 10 -10 10 2 -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_voxDim.nii.gz" --feature segmentLength --voxDim 2 3 4 -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_mask.nii.gz" --feature segmentLength --template "%test_data_dir%\L_LGN.nii.gz" --mask "%test_data_dir%\L_LGN_mask.nii.gz" --maskLabel 1 -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\img_smooth.nii.gz" --feature segmentLength --voxDim 4 --anisotropicSmoothing 2 10 -v error
python "%batchDir%check_output.py" sum "%out_dir%\img_count.nii.gz" 100000 300000
python "%batchDir%check_output.py" sum "%out_dir%\img_length.nii.gz" 142000 142400
python "%batchDir%check_output.py" sum "%out_dir%\img_length_weighted.nii.gz" 284000 284800
python "%batchDir%check_output.py" sum "%out_dir%\img_DEC.nii.gz" 213000 213900
python "%batchDir%check_output.py" sum "%out_dir%\img_DEC_weighted.nii.gz" 426000 427800
python "%batchDir%check_output.py" sum "%out_dir%\img_template.nii.gz" 142000 142400
python "%batchDir%check_output.py" sum "%out_dir%\img_bbox.nii.gz" 100 1000
python "%batchDir%check_output.py" sum "%out_dir%\img_voxDim.nii.gz" 142000 142400
python "%batchDir%check_output.py" sum "%out_dir%\img_mask.nii.gz" 1 100
python "%batchDir%check_output.py" exists "%out_dir%\img_smooth.nii.gz"
echo.

echo "=========="
echo "===Test 41: track2img with spherical functions and harmonics, and img2track"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\sph.nii.gz" --feature segmentLength --voxDim 4 --SF 7 --SF_smoothing 15 --SH 4 -v error
call "%batchDir%trekker_win.exe" track2img "%test_data_dir%\random_1K.vtk" "%out_dir%\sph_weighted.nii.gz" --feature segmentLength --voxDim 4 --SF 7 --weights "%out_dir%\inputs\weights_2.float" -v error
python "%batchDir%check_output.py" sum "%out_dir%\sph.nii.gz" 142000 142400
python "%batchDir%check_output.py" sum "%out_dir%\sph_weighted.nii.gz" 284000 284800
python "%batchDir%check_output.py" exists "%out_dir%\sph_SH.nii.gz" "%out_dir%\sph_smooth.nii.gz" "%out_dir%\sph_smooth_SH.nii.gz"
call "%batchDir%trekker_win.exe" img2track "%test_data_dir%\L_LGN_mask.nii.gz" "%test_data_dir%\random_1K.vtk" "%out_dir%\img2track.float" -v error
call "%batchDir%trekker_win.exe" img2track "%test_data_dir%\FOD.nii.gz" "%test_data_dir%\random_1K.vtk" "%out_dir%\img2track_4D.float" -v error
call "%batchDir%trekker_win.exe" img2track "%test_data_dir%\FOD.nii.gz" "%test_data_dir%\random_1K.vtk" "%out_dir%\img2track_SH.float" --SH -v error
call "%batchDir%trekker_win.exe" img2track "%out_dir%\sph.nii.gz" "%test_data_dir%\random_1K.vtk" "%out_dir%\img2track_SF.float" --SF --SF_smoothing 10 -v error
echo --- Expected sizes are 4 bytes x number of points x number of values at each point ---
python "%batchDir%check_output.py" size "%out_dir%\img2track.float" 622916
python "%batchDir%check_output.py" size "%out_dir%\img2track_4D.float" 9343740
python "%batchDir%check_output.py" size "%out_dir%\img2track_SH.float" 622916
python "%batchDir%check_output.py" size "%out_dir%\img2track_SF.float" 622916
echo.

echo "=========="
echo "===Test 42: track2surf with all features"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track2surf "%test_data_dir%\WBT.vtk" "%test_data_dir%\L_V1.vtk" "%out_dir%\surf_map.vtk" dens --feature streamlineDensity -v error
call "%batchDir%trekker_win.exe" track2surf "%test_data_dir%\WBT.vtk" "%out_dir%\surf_map.vtk" "%out_dir%\surf_map2.vtk" count --feature streamlineCount -v error
call "%batchDir%trekker_win.exe" track2surf "%test_data_dir%\WBT.vtk" "%out_dir%\surf_map2.vtk" "%out_dir%\surf_map3.vtk" angle --feature contactAngle -v error
call "%batchDir%trekker_win.exe" track2surf "%test_data_dir%\WBT.vtk" "%out_dir%\surf_map3.vtk" "%out_dir%\surf_map4.vtk" dir --feature contactDirection -v error
echo --- The last surface should have the fields for all the features. contactDirection has three values. ---
call "%batchDir%trekker_win.exe" fieldExport "%out_dir%\surf_map4.vtk" "%out_dir%\surf_map_face.csv" --fields face_dens,face_count,face_angle,face_dir -v error
call "%batchDir%trekker_win.exe" fieldExport "%out_dir%\surf_map4.vtk" "%out_dir%\surf_map_vertex.csv" --fields vertex_dens,vertex_count,vertex_angle,vertex_dir -v error
python "%batchDir%check_output.py" lines "%out_dir%\surf_map_face.csv" 8269
python "%batchDir%check_output.py" lines "%out_dir%\surf_map_vertex.csv" 4135
echo.

echo "=========="
echo "===Test 43: purifibre with all options"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" purifibre "%test_data_dir%\random_1K.vtk" "%out_dir%\purifibre.vtk" --purify 10 --trim 20 --voxDim 5 --anisotropicSmoothing 2 10 --sphericalSmoothing 10 --save_fico "%out_dir%\purifibre_fico.vtk" -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\purifibre.vtk" 900
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\purifibre_fico.vtk" 1000
python "%batchDir%check_output.py" field "%batchDir%trekker_win.exe" "%out_dir%\purifibre_fico.vtk" FICO
echo.

echo "=========="
echo "===Test 44: filter with different pathway rules"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\f_enter.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" --saveDiscarded "%out_dir%\f_enter_discarded.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\f_not_enter.vtk" -p discard_if_enters "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\f_exit.vtk" -p require_exit "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\f_not_exit.vtk" -p discard_if_exits "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\f_end.vtk" -p require_end_inside_A "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\f_not_end.vtk" -p discard_if_ends_inside "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\f_both.vtk" -p require_entry "%test_data_dir%\L_LGN.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -v error
echo --- Each pair should add up to 100000, which is the number of streamlines in the input ---
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\f_enter.vtk" 3265 3275
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\f_enter_discarded.vtk" 96725 96735
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\f_not_enter.vtk" 96725 96735
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\f_exit.vtk" 2379 2389
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\f_not_exit.vtk" 97611 97621
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\f_end.vtk" 1820 1830
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\f_not_end.vtk" 98170 98180
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\f_both.vtk" 625 635
echo.

echo "=========="
echo "===Test 45: filter with different region definitions"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_sphere.vtk" -p require_entry -27,-23,-3,5 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_label.vtk" -p require_entry "%test_data_dir%\L_LGN_mask.nii.gz" label 1 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_pvf.vtk" -p require_entry "%test_data_dir%\L_V1.nii.gz" pvf -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_2D.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" 2D -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_res.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" 0.5 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_flip.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" flipNormals -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_sphere.vtk" 1650 1662
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_label.vtk" 1908 1920
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_pvf.vtk" 4617 4629
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_2D.vtk" 3197 3207
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_res.vtk" 3265 3275
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_flip.vtk" 2323 2333
echo --- Regions defined with a field of the surface, with a label file, and with a disc on the surface ---
copy /Y "%test_data_dir%\L_LGN.vtk" "%out_dir%\LGN_label.vtk" >nul
call "%batchDir%trekker_win.exe" fieldImport "%out_dir%\LGN_label.vtk" "%out_dir%\inputs\vert_ones.int" VERTEX int 1 label -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_field.vtk" -p require_entry "%out_dir%\LGN_label.vtk" label,1 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_file.vtk" -p require_entry "%test_data_dir%\L_LGN.vtk" "%out_dir%\inputs\vert_ones.int,VERT,int,1" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_file_float.vtk" -p require_entry "%test_data_dir%\L_LGN.vtk" "%out_dir%\inputs\vert_ones.float,VERT,float,1" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_file_face.vtk" -p require_entry "%test_data_dir%\L_LGN.vtk" "%out_dir%\inputs\face_density.txt,FACE,ascii,1" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_disc.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -10,-80,5,10 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_disc_file.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" "%out_dir%\inputs\disc.int,VERT,int,1" -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_field.vtk" 1486 1496
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_file.vtk" 1486 1496
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_file_float.vtk" 1486 1496
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_file_face.vtk" 1486 1496
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\r_disc.vtk" 1380 1392
python "%batchDir%check_output.py" samecount "%batchDir%trekker_win.exe" "%out_dir%\r_disc.vtk" "%out_dir%\r_disc_file.vtk"
echo --- The following should give an error, because the second region does not exist ---
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\r_unknown.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -p require_entry "%out_dir%\unknown.xyz" -v error
python "%batchDir%check_output.py" missing "%out_dir%\r_unknown.vtk"
echo.

echo "=========="
echo "===Test 46: filter with length, output, and seed options"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\o_min.vtk" --minlength 50 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\o_max.vtk" --maxlength 50 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\o_maxOut.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" --maxOut 100 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\o_oneSided.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_trials 10 --oneSided -p require_entry "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\o_skipSeed.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_trials 10 --oneSided --skipSeed -p require_entry "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\o_inOrder.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_trials 10 --inOrder -p require_entry_A "%test_data_dir%\L_V1.vtk" -p require_exit_A "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\o_stop.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_trials 10 -p stop_at_entry_A "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\o_stopAtMax.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_trials 10 --maxlength 50 --stopAtMax -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\o_min.vtk" 65988 65998
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\o_max.vtk" 34002 34012
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\o_maxOut.vtk" 100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\o_oneSided.vtk" 600 640
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\o_skipSeed.vtk" 1 640
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\o_inOrder.vtk" 400 500
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\o_stop.vtk" 1470 1500
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\o_stopAtMax.vtk" 1470 1500
echo.

echo "=========="
echo "===Test 47: track with different output formats and the json file"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\t_vtk.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\t_tck.tck" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\t_trx.trx" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\t_ascii.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --ascii -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\t_seedIndex.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --saveSeedIndexField -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\t_write.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --writeStepSize 2 -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\t_vtk.vtk" 190 200
python "%batchDir%check_output.py" json "%out_dir%\t_vtk.json"
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\t_tck.tck" 190 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\t_trx.trx" 190 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\t_ascii.vtk" 190 200
python "%batchDir%check_output.py" field "%batchDir%trekker_win.exe" "%out_dir%\t_seedIndex.vtk" seedIndex
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\t_write.vtk" 190 200
echo.

echo "=========="
echo "===Test 48: track with different seed definitions"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_sphere.vtk" --seed -27,-23,-3,2 --seed_count 100 --seed_trials 10 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_image.vtk" --seed "%test_data_dir%\L_LGN.nii.gz" --seed_count 100 --seed_trials 10 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_discard.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --discard_seed -27,-23,0,4 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_face.vtk" --seed "%test_data_dir%\L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_faceDensity "%out_dir%\inputs\face_density.txt" ascii -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_vert.vtk" --seed "%test_data_dir%\L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_vertDensity "%out_dir%\inputs\vert_ones.int" int -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_field.vtk" --seed "%out_dir%\LGN_label.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_fieldDensity label -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_norm.vtk" --seed "%test_data_dir%\L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_useSurfNorm -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_density.vtk" --seed "%test_data_dir%\L_LGN.nii.gz" --seed_density 1 --seed_trials 10 -v error
echo --- Seeding densities that are zero everywhere should not give any streamlines ---
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_face_zero.vtk" --seed "%test_data_dir%\L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_faceDensity "%out_dir%\inputs\face_zeros.txt" ascii -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\s_vert_zero.vtk" --seed "%test_data_dir%\L_LGN.vtk" 2D --seed_count 100 --seed_trials 10 --seed_surf_vertDensity "%out_dir%\inputs\vert_zeros.int" int -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_sphere.vtk" 90 100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_image.vtk" 90 100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_discard.vtk" 190 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_face.vtk" 90 100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_vert.vtk" 90 100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_field.vtk" 90 100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_norm.vtk" 80 100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_density.vtk" 900 1100
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_face_zero.vtk" 0
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\s_vert_zero.vtk" 0
echo.

echo "=========="
echo "===Test 49: track with pathway options"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\p_length.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --minlength 20 --maxlength 60 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\p_stopAtMax.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --maxlength 20 --stopAtMax -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\p_skipSeed.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --oneSided --skipSeed -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\p_discard.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 -p discard_if_enters "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\p_inOrder.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --inOrder -p require_entry_A "%test_data_dir%\L_V1.vtk" -p require_exit_A "%test_data_dir%\L_V1.vtk" -v error
echo --- Filtering the outputs with the same options should not remove any streamlines ---
call "%batchDir%trekker_win.exe" filter "%out_dir%\p_length.vtk" -o "%out_dir%\p_length_out.vtk" --minlength 19 --maxlength 61 -v error
call "%batchDir%trekker_win.exe" filter "%out_dir%\p_stopAtMax.vtk" -o "%out_dir%\p_stopAtMax_out.vtk" --maxlength 21 -v error
call "%batchDir%trekker_win.exe" filter "%out_dir%\p_discard.vtk" -o "%out_dir%\p_discard_out.vtk" -p discard_if_enters "%test_data_dir%\L_V1.vtk" -v error
python "%batchDir%check_output.py" samecount "%batchDir%trekker_win.exe" "%out_dir%\p_length.vtk" "%out_dir%\p_length_out.vtk"
python "%batchDir%check_output.py" samecount "%batchDir%trekker_win.exe" "%out_dir%\p_stopAtMax.vtk" "%out_dir%\p_stopAtMax_out.vtk"
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\p_skipSeed.vtk" 180 200
python "%batchDir%check_output.py" samecount "%batchDir%trekker_win.exe" "%out_dir%\p_discard.vtk" "%out_dir%\p_discard_out.vtk"
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\p_inOrder.vtk" 100 200
echo.

echo "=========="
echo "===Test 50: track with algorithm, sampling, and probe parameters"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\a_step.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --stepSize 0.1 --minRadiusOfCurvature 1 --minDataSupport 0.1 --dataSupportExponent 2 --ignoreWeakLinks 0.01 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\a_order.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --orderOfDirections xYZ -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\a_nodisc.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --dontDiscretizeFod -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\a_sampling.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --maxEstInterval 2 --initMaxEstTrials 50 --propMaxEstTrials 20 --maxSamplingPerStep 100 --samplingQuality 4 -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\a_best.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --useBestAtInit -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\a_legacy.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --useLegacySampling -v error
call "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\a_probe.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 200 --seed_trials 10 --probeLength 0.5 --probeRadius 0.3 --probeCount 3 --probeQuality 5 -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\a_step.vtk" 180 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\a_order.vtk" 180 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\a_nodisc.vtk" 180 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\a_sampling.vtk" 180 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\a_best.vtk" 180 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\a_legacy.vtk" 180 200
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\a_probe.vtk" 180 200
echo.

echo "=========="
echo "===Test 51: dMRI reconstruction of a small phantom"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" dMRI recon tran_shi_2015 "%out_dir%\inputs\dMRI.nii.gz" "%out_dir%\recon_FOD.nii.gz" "%out_dir%\recon_tissue.nii.gz" --mask "%out_dir%\inputs\dMRI_mask.nii.gz" --gradient "%out_dir%\inputs\dMRI.bval" "%out_dir%\inputs\dMRI.bvec" --order 4 -v error
python "%batchDir%check_output.py" exists "%out_dir%\recon_FOD.nii.gz" "%out_dir%\recon_tissue.nii.gz"
call "%batchDir%trekker_win.exe" info "%out_dir%\recon_FOD.nii.gz"
echo.

echo "=========="
echo "===Test 52: autoencoder encode, decode, modelTest, and findClusterCenters"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" --help | findstr /C:"autoencoder" >nul
if errorlevel 1 (
    echo Skipped, because Trekker is built without the autoencoder
    goto autoencoder_done
)
call "%batchDir%trekker_win.exe" autoencoder modelTest "%test_data_dir%\random_1K.vtk" --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
call "%batchDir%trekker_win.exe" autoencoder encode "%test_data_dir%\random_1K.vtk" "%out_dir%\ae.bin" --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
call "%batchDir%trekker_win.exe" autoencoder decode "%out_dir%\ae.bin" "%out_dir%\ae.vtk" --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
call "%batchDir%trekker_win.exe" autoencoder decode "%out_dir%\ae.bin" "%out_dir%\ae_resampled.vtk" --resampleStepSize 1 --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
echo --- Latent representations have 2 x 64 float values for each streamline ---
python "%batchDir%check_output.py" size "%out_dir%\ae.bin" 512000
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\ae.vtk" 256000
python "%batchDir%check_output.py" points "%batchDir%trekker_win.exe" "%out_dir%\ae_resampled.vtk" 130000 160000
call "%batchDir%trekker_win.exe" autoencoder findClusterCenters "%out_dir%\ae.bin" "%out_dir%\ae_centers.clc" --closestStreamlines "%out_dir%\ae_closest.bin" --maxDist 100 --distScaler 0.079 --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
call "%batchDir%trekker_win.exe" autoencoder decode "%out_dir%\ae_centers.clc" "%out_dir%\ae_centers.vtk" --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\ae_closest.vtk" --selection "%out_dir%\ae_closest.bin" -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\ae_centers.vtk" 50 300
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\ae_closest.vtk" 50 300
echo --- The following should give an error, because the latent dimension of the model is 64 ---
call "%batchDir%trekker_win.exe" autoencoder encode "%test_data_dir%\random_1K.vtk" "%out_dir%\ae_wrong.bin" --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 32 0 float --useCPU -v error
python "%batchDir%check_output.py" missing "%out_dir%\ae_wrong.bin"
mkdir "%out_dir%\ae_folder"
copy /Y "%out_dir%\sel_first.vtk" "%out_dir%\ae_folder\first.vtk" >nul
copy /Y "%out_dir%\sel_last.vtk" "%out_dir%\ae_folder\last.vtk" >nul
call "%batchDir%trekker_win.exe" autoencoder encode "%out_dir%\ae_folder" "%out_dir%\ae_folder_latent" --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
call "%batchDir%trekker_win.exe" autoencoder decode "%out_dir%\ae_folder_latent" "%out_dir%\ae_folder_decoded" --vtk --model "%test_data_dir%\models\SAE_1D_Shams_etal.pt" 256 64 0 float --useCPU -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\ae_folder_decoded\first.vtk" 400
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\ae_folder_decoded\last.vtk" 600
:autoencoder_done
echo.

echo "=========="
echo "===Test 53: inputs are not overwritten when they are also given as the output"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\same_vtk.vtk" --ordered 1 500 -v error
copy /Y "%out_dir%\same_vtk.vtk" "%out_dir%\same_vtk_copy.vtk" >nul
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\same_tck.tck" --ordered 1 500 -v error
copy /Y "%out_dir%\same_tck.tck" "%out_dir%\same_tck_copy.tck" >nul
call "%batchDir%trekker_win.exe" select "%test_data_dir%\random_1K.vtk" "%out_dir%\same_trx.trx" --ordered 1 500 -v error
copy /Y "%out_dir%\same_trx.trx" "%out_dir%\same_trx_copy.trx" >nul
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%out_dir%\same_vtk.vtk" "%out_dir%\same_vtk.vtk" -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" resample "%out_dir%\same_vtk.vtk" "%out_dir%\same_vtk.vtk" --stepSize 1 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" select "%out_dir%\same_vtk.vtk" "%out_dir%\same_vtk.vtk" --ordered 1 50 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" purifibre "%out_dir%\same_vtk.vtk" "%out_dir%\same_vtk.vtk" -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%out_dir%\same_vtk.vtk" -o "%out_dir%\same_vtk.vtk" --minlength 50 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" merge "%out_dir%\same_vtk.vtk" --include "%out_dir%\same_vtk.vtk" "%test_data_dir%\random_1K.vtk" -f
python "%batchDir%check_output.py" same "%out_dir%\same_vtk.vtk" "%out_dir%\same_vtk_copy.vtk"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%out_dir%\same_tck.tck" "%out_dir%\same_tck.tck" -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" resample "%out_dir%\same_tck.tck" "%out_dir%\same_tck.tck" --stepSize 1 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" select "%out_dir%\same_tck.tck" "%out_dir%\same_tck.tck" --ordered 1 50 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" purifibre "%out_dir%\same_tck.tck" "%out_dir%\same_tck.tck" -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%out_dir%\same_tck.tck" -o "%out_dir%\same_tck.tck" --minlength 50 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" merge "%out_dir%\same_tck.tck" --include "%out_dir%\same_tck.tck" "%test_data_dir%\random_1K.vtk" -f
python "%batchDir%check_output.py" same "%out_dir%\same_tck.tck" "%out_dir%\same_tck_copy.tck"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%out_dir%\same_trx.trx" "%out_dir%\same_trx.trx" -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" resample "%out_dir%\same_trx.trx" "%out_dir%\same_trx.trx" --stepSize 1 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" select "%out_dir%\same_trx.trx" "%out_dir%\same_trx.trx" --ordered 1 50 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" purifibre "%out_dir%\same_trx.trx" "%out_dir%\same_trx.trx" -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%out_dir%\same_trx.trx" -o "%out_dir%\same_trx.trx" --minlength 50 -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" merge "%out_dir%\same_trx.trx" --include "%out_dir%\same_trx.trx" "%test_data_dir%\random_1K.vtk" -f
python "%batchDir%check_output.py" same "%out_dir%\same_trx.trx" "%out_dir%\same_trx_copy.trx"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" diff "%out_dir%\same_vtk.vtk" "%test_data_dir%\random_1K.vtk" --out_diff "%out_dir%\same_vtk.vtk" -f
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\same_vtk.vtk" --seed "%out_dir%\same_vtk.vtk" --seed_count 10 -f
python "%batchDir%check_output.py" same "%out_dir%\same_vtk.vtk" "%out_dir%\same_vtk_copy.vtk"
echo --- Output is not an input here, so it should be overwritten ---
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" convert "%out_dir%\same_vtk.vtk" "%out_dir%\same_vtk_copy.vtk" -f
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\same_vtk_copy.vtk" 500
echo.

echo "=========="
echo "===Test 54: .trx files without streamlines"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\empty.trx" --minlength 100000 -v error
python "%batchDir%check_output.py" exists "%out_dir%\empty.trx"
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\empty.trx" 0
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" info "%out_dir%\empty.trx"
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" convert "%out_dir%\empty.trx" "%out_dir%\empty_trx.tck"
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\empty_trx.tck" 0
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" convert "%out_dir%\empty_trx.tck" "%out_dir%\empty_tck.trx" --dtype float32
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\empty_tck.trx" 0
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" track2img "%out_dir%\empty.trx" "%out_dir%\empty.nii.gz"
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" track2img "%out_dir%\empty.trx" "%out_dir%\empty.nii.gz" --template "%test_data_dir%\L_LGN.nii.gz"
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" merge "%out_dir%\empty_merged.trx" --include "%out_dir%\empty.trx" "%test_data_dir%\random_1K.vtk"
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\empty_merged.trx" 1000
echo --- An existing file should be replaced with the empty one ---
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" convert "%out_dir%\empty_trx.tck" "%out_dir%\empty_merged.trx" -f
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\empty_merged.trx" 0
echo.

echo "=========="
echo "===Test 55: exit codes"
echo "=========="
echo.
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" info "%test_data_dir%\random_1K.vtk"
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" info "%test_data_dir%\L_LGN.vtk"
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\exit.tck"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\exit.tck"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\exit.tck" -v quiet
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\exit.trk"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\exit.txt"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%out_dir%\does_not_exist.vtk" "%out_dir%\exit.vtk"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" info "%test_data_dir%\models\SAE_1D_Shams_etal.pt"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" fieldRemove "%test_data_dir%\random_1K.vtk" doesNotExist
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" fieldExport "%test_data_dir%\random_1K.vtk" "%out_dir%\exit.txt" --fields doesNotExist
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" surface smooth "%test_data_dir%\random_1K.vtk" "%out_dir%\exit_surf.vtk"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\exit.vtk" -p wrong_rule "%test_data_dir%\L_LGN.vtk"
python "%batchDir%check_output.py" missing "%out_dir%\exit.vtk"
echo --- A file that is not a tractogram should give an error ---
copy /Y "%test_data_dir%\models\SAE_1D_Shams_etal.pt" "%out_dir%\corrupt.tck" >nul
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" info "%out_dir%\corrupt.tck"
copy /Y "%test_data_dir%\models\SAE_1D_Shams_etal.pt" "%out_dir%\corrupt.vtk" >nul
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" info "%out_dir%\corrupt.vtk"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" convert "%out_dir%\corrupt.tck" "%out_dir%\exit.vtk"
echo.

echo "=========="
echo "===Test 56: invalid sphere, disc and resolution values in rules"
echo "=========="
echo.
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -8,-95,0,1e50
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -8,-95,0,10mm
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" nan,-95,0,10
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -8,-95,0,inf
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -8,-95,0,0
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -8,-95,0
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" 0
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -1
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry 8,-95,0,1e50
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_rule.vtk" -p require_entry 8,-95,0,10mm
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\bad_rule.vtk" --seed -27,-23,-3,1e50 --seed_count 10
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\bad_rule.vtk" --seed -27,-23,-3,2mm --seed_count 10
python "%batchDir%check_output.py" missing "%out_dir%\bad_rule.vtk"
echo --- Order of the resolution and the disc should not matter ---
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\rule_disc_1.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -10,-80,5,10 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\rule_disc_2.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" 0.5 -10,-80,5,10 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\rule_disc_3.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -10,-80,5,10 0.5 -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\rule_disc_1.vtk" 1380 1392
python "%batchDir%check_output.py" samecount "%batchDir%trekker_win.exe" "%out_dir%\rule_disc_1.vtk" "%out_dir%\rule_disc_2.vtk"
python "%batchDir%check_output.py" samecount "%batchDir%trekker_win.exe" "%out_dir%\rule_disc_1.vtk" "%out_dir%\rule_disc_3.vtk"
echo.

echo "=========="
echo "===Test 57: error messages for invalid rules and seeds"
echo "=========="
echo.
python "%batchDir%check_output.py" message "Invalid sphere: 8,-95,0,1e50" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry 8,-95,0,1e50
python "%batchDir%check_output.py" message "Invalid sphere: 8,-95,0." "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry 8,-95,0
python "%batchDir%check_output.py" message "Unknown region: unknown.xyz" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry unknown.xyz
python "%batchDir%check_output.py" message "Invalid surface argument: -8,-95,0,10mm" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -8,-95,0,10mm
python "%batchDir%check_output.py" message "Invalid surface argument: label,99999999999" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" label,99999999999
python "%batchDir%check_output.py" message "Repeated or conflicting surface arguments" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" 0.5 0.7
python "%batchDir%check_output.py" message "Disc radius must be positive" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" -8,-95,0,0
python "%batchDir%check_output.py" message "Surface discretization resolution must be positive" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry "%test_data_dir%\L_V1.vtk" 0
python "%batchDir%check_output.py" message "Invalid image label or volume index: abc" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry "%test_data_dir%\L_LGN_mask.nii.gz" label abc
python "%batchDir%check_output.py" message "Invalid image label or volume index: 1x" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry "%test_data_dir%\L_LGN_mask.nii.gz" label 1x
python "%batchDir%check_output.py" message "Unexpected argument after the image definition: 2" "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\bad_message.vtk" -p require_entry "%test_data_dir%\L_LGN_mask.nii.gz" label 1 2
python "%batchDir%check_output.py" message "Invalid sphere: -27,-23,-3,2mm" "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\bad_message.vtk" --seed -27,-23,-3,2mm --seed_count 10
python "%batchDir%check_output.py" message "Invalid surface argument: 10mm" "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\bad_message.vtk" --seed "%test_data_dir%\L_V1.vtk" 10mm --seed_count 10
python "%batchDir%check_output.py" missing "%out_dir%\bad_message.vtk"
echo.

echo "=========="
echo "===Test 58: options and several regions for --discard_seed"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\ds_V1.vtk" --seed "%test_data_dir%\L_LGN.vtk" --discard_seed "%test_data_dir%\L_V1.vtk" 0.5 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\ds_LGN.vtk" --seed "%test_data_dir%\L_LGN.vtk" --discard_seed "%test_data_dir%\L_LGN.vtk" 0.5 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\ds_first.vtk" --seed "%test_data_dir%\L_LGN.vtk" --discard_seed "%test_data_dir%\L_LGN.vtk" 0.5 --discard_seed "%test_data_dir%\L_V1.vtk" 0.5 -v error
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\ds_second.vtk" --seed "%test_data_dir%\L_LGN.vtk" --discard_seed "%test_data_dir%\L_V1.vtk" 0.5 --discard_seed "%test_data_dir%\L_LGN.vtk" 0.5 -v error
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\ds_V1.vtk" 1 100000
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\ds_LGN.vtk" 0
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\ds_first.vtk" 0
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\ds_second.vtk" 0
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\ds_label.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 20 --discard_seed "%test_data_dir%\L_LGN_mask.nii.gz" label 7
python "%batchDir%check_output.py" message "Invalid surface argument" "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\ds_bad.vtk" --seed "%test_data_dir%\L_LGN.vtk" --discard_seed "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_V1.vtk"
python "%batchDir%check_output.py" message "Invalid surface argument" "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\ds_bad.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 20 --discard_seed "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_V1.vtk"
python "%batchDir%check_output.py" message "Unexpected argument after the sphere definition" "%batchDir%trekker_win.exe" filter "%test_data_dir%\WBT.vtk" -o "%out_dir%\ds_bad.vtk" --seed "%test_data_dir%\L_LGN.vtk" --discard_seed -27,-23,0,4 -27,-23,0,2
python "%batchDir%check_output.py" message "Unexpected argument after the sphere definition" "%batchDir%trekker_win.exe" track "%test_data_dir%\FOD.nii.gz" -o "%out_dir%\ds_bad.vtk" --seed "%test_data_dir%\L_LGN.vtk" --seed_count 20 --discard_seed -27,-23,0,4 -27,-23,0,2
python "%batchDir%check_output.py" missing "%out_dir%\ds_bad.vtk"
echo.

echo "=========="
echo "===Test 59: convert, fieldExport, fieldImport and fieldRemove with surface meshes"
echo "=========="
echo.
echo --- Surface meshes ---
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" convert "%test_data_dir%\L_LGN.vtk" "%out_dir%\m.gii"
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" convert "%out_dir%\m.gii" "%out_dir%\m.vtk"
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" surface flipNorm "%out_dir%\m.vtk" "%out_dir%\m_flip.gii"
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" fieldImport "%out_dir%\m.vtk" "%out_dir%\inputs\vert_ones.int" VERTEX int 1 ones
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" fieldExport "%out_dir%\m.vtk" "%out_dir%\m_ones.csv" --fields ones --skipFieldNames
python "%batchDir%check_output.py" lines "%out_dir%\m_ones.csv" 402
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" fieldImport "%out_dir%\m.vtk" "%out_dir%\inputs\vert_ones.int" VERTEX int 1 ones
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" fieldImport "%out_dir%\m.vtk" "%out_dir%\inputs\vert_ones.int" VERTEX int 1 ones -f
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" fieldRemove "%out_dir%\m.vtk" ones
python "%batchDir%check_output.py" message "was not found" "%batchDir%trekker_win.exe" fieldRemove "%out_dir%\m.vtk" ones
python "%batchDir%check_output.py" message "was not found" "%batchDir%trekker_win.exe" fieldExport "%out_dir%\m.vtk" "%out_dir%\m_missing.csv" --fields ones
python "%batchDir%check_output.py" missing "%out_dir%\m_missing.csv"
echo --- Options and formats that are not for surface meshes ---
python "%batchDir%check_output.py" message "only vtk/gii are supported" "%batchDir%trekker_win.exe" convert "%test_data_dir%\L_LGN.vtk" "%out_dir%\m_bad.tck"
python "%batchDir%check_output.py" message "only available for tractograms" "%batchDir%trekker_win.exe" convert "%test_data_dir%\L_LGN.vtk" "%out_dir%\m_bad.vtk" --ascii
python "%batchDir%check_output.py" message "requires a reference image" "%batchDir%trekker_win.exe" convert "%test_data_dir%\L_LGN.vtk" "%out_dir%\m_bad.vtk" --mode FSLtoRASmm
python "%batchDir%check_output.py" message "requires a .mgz or .mgh reference image" "%batchDir%trekker_win.exe" convert "%test_data_dir%\L_LGN.vtk" "%out_dir%\m_bad.vtk" --mode Freesurfer2RASmm --reference "%test_data_dir%\FOD.nii.gz"
python "%batchDir%check_output.py" message "only vtk/trx are supported" "%batchDir%trekker_win.exe" fieldRemove "%out_dir%\m.gii" ones
python "%batchDir%check_output.py" message "VERTEX" "%batchDir%trekker_win.exe" fieldImport "%out_dir%\m.vtk" "%out_dir%\inputs\vert_ones.int" POINT int 1 bad
echo --- Options that are not for tractograms ---
copy /Y "%test_data_dir%\random_1K.vtk" "%out_dir%\m_track.vtk" >nul
python "%batchDir%check_output.py" message "only available for surface meshes" "%batchDir%trekker_win.exe" convert "%test_data_dir%\random_1K.vtk" "%out_dir%\m_bad.vtk" --mode FSLtoRASmm --reference "%test_data_dir%\FOD.nii.gz"
python "%batchDir%check_output.py" message "only available for surface meshes" "%batchDir%trekker_win.exe" fieldImport "%out_dir%\m_track.vtk" "%out_dir%\inputs\ids.int" STREAMLINE int 1 id --LUT "%out_dir%\inputs\ids.txt"
python "%batchDir%check_output.py" message "STREAMLINE" "%batchDir%trekker_win.exe" fieldImport "%out_dir%\m_track.vtk" "%out_dir%\inputs\ids.int" VERTEX int 1 id
python "%batchDir%check_output.py" same "%test_data_dir%\random_1K.vtk" "%out_dir%\m_track.vtk"
python "%batchDir%check_output.py" missing "%out_dir%\m_bad.vtk"
echo --- A .vtk file without streamlines is a tractogram ---
call "%batchDir%trekker_win.exe" filter "%test_data_dir%\random_1K.vtk" -o "%out_dir%\m_empty.vtk" --minlength 100000 -v error
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" convert "%out_dir%\m_empty.vtk" "%out_dir%\m_empty.tck"
python "%batchDir%check_output.py" count "%batchDir%trekker_win.exe" "%out_dir%\m_empty.tck" 0
echo --- These commands are not under surface anymore ---
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" surface convert "%test_data_dir%\L_LGN.vtk" "%out_dir%\m_bad.vtk"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" surface fieldRemove "%out_dir%\m.vtk" ones
echo.

echo "=========="
echo "===Test 60: merge and diff with surface meshes"
echo "=========="
echo.
mkdir "%out_dir%\merge_surf"
call "%batchDir%trekker_win.exe" convert "%test_data_dir%\L_LGN.vtk" "%out_dir%\merge_surf\a_LGN.gii" -v error
call "%batchDir%trekker_win.exe" convert "%test_data_dir%\L_V1.vtk" "%out_dir%\merge_surf\a_V1.vtk" -v error
copy /Y "%test_data_dir%\random_1K.vtk" "%out_dir%\merge_surf\tracks.vtk" >nul
call "%batchDir%trekker_win.exe" surface splitWithPlane "%test_data_dir%\L_LGN.vtk" "%out_dir%\ms_front.vtk" "%out_dir%\ms_behind.vtk" --point -23 -22 -5 --normal 0 0 1 -v error
echo --- Vertex counts are 402 and 4134 ---
call "%batchDir%trekker_win.exe" merge "%out_dir%\ms_two.vtk" --include "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_V1.vtk" -v error
call "%batchDir%trekker_win.exe" merge "%out_dir%\ms_wildcard.vtk" --include "%out_dir%\merge_surf\a_*" -v error
call "%batchDir%trekker_win.exe" merge "%out_dir%\ms_exclude.vtk" --include "%out_dir%\merge_surf\*" --exclude "%out_dir%\merge_surf\tracks.vtk" "%out_dir%\merge_surf\a_V1.vtk" -v error
call "%batchDir%trekker_win.exe" diff "%out_dir%\ms_two.vtk" "%test_data_dir%\L_V1.vtk" --out_diff "%out_dir%\ms_diff.vtk" -v error
call "%batchDir%trekker_win.exe" merge "%out_dir%\ms_glue.vtk" --include "%out_dir%\ms_front.vtk" "%out_dir%\ms_behind.vtk" --glue -v error
python "%batchDir%check_output.py" vertices "%batchDir%trekker_win.exe" "%out_dir%\ms_two.vtk" 4536
python "%batchDir%check_output.py" vertices "%batchDir%trekker_win.exe" "%out_dir%\ms_wildcard.vtk" 4536
python "%batchDir%check_output.py" vertices "%batchDir%trekker_win.exe" "%out_dir%\ms_exclude.vtk" 402
python "%batchDir%check_output.py" vertices "%batchDir%trekker_win.exe" "%out_dir%\ms_diff.vtk" 402
python "%batchDir%check_output.py" vertices "%batchDir%trekker_win.exe" "%out_dir%\ms_glue.vtk" 538
echo --- Only two surface meshes can be glued ---
python "%batchDir%check_output.py" message "requires exactly two" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%out_dir%\ms_front.vtk" --glue
python "%batchDir%check_output.py" message "requires exactly two" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%out_dir%\ms_front.vtk" "%out_dir%\ms_behind.vtk" "%test_data_dir%\L_LGN.vtk" --glue
python "%batchDir%check_output.py" message "requires exactly two" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%out_dir%\ms_*.vtk" --glue
python "%batchDir%check_output.py" message "requires exactly two" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%out_dir%\ms_front.vtk" "%out_dir%\ms_behind.vtk" --exclude "%test_data_dir%\L_LGN.vtk" --glue
python "%batchDir%check_output.py" message "requires exactly two" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%out_dir%\ms_front.vtk" "%out_dir%\ms_front.vtk" --glue
python "%batchDir%check_output.py" message "requires exactly two" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%out_dir%\ms_front.vtk" "%test_data_dir%\random_1K.vtk" --glue
python "%batchDir%check_output.py" message "requires exactly two" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%test_data_dir%\random_1K.vtk" "%out_dir%\merge_surf\tracks.vtk" --glue
python "%batchDir%check_output.py" message "must be open" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_V1.vtk" --glue
echo --- Other errors ---
python "%batchDir%check_output.py" message "merged together" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.vtk" --include "%out_dir%\merge_surf\*"
python "%batchDir%check_output.py" message "is also an input" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_two.vtk" --include "%out_dir%\ms_two.vtk" "%test_data_dir%\L_V1.vtk" -f
python "%batchDir%check_output.py" message "only vtk/gii are supported" "%batchDir%trekker_win.exe" merge "%out_dir%\ms_bad.tck" --include "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_V1.vtk"
python "%batchDir%check_output.py" message "both surface meshes" "%batchDir%trekker_win.exe" diff "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\random_1K.vtk" --out_diff "%out_dir%\ms_bad.vtk"
python "%batchDir%check_output.py" message "only available for tractograms" "%batchDir%trekker_win.exe" diff "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_V1.vtk" --out_same "%out_dir%\ms_bad.vtk"
python "%batchDir%check_output.py" message "Nothing is left" "%batchDir%trekker_win.exe" diff "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_LGN.vtk" --out_diff "%out_dir%\ms_bad.vtk"
python "%batchDir%check_output.py" missing "%out_dir%\ms_bad.vtk"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" surface merge "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_V1.vtk" "%out_dir%\ms_bad.vtk"
python "%batchDir%check_output.py" fails "%batchDir%trekker_win.exe" surface diff "%test_data_dir%\L_LGN.vtk" "%test_data_dir%\L_V1.vtk" "%out_dir%\ms_bad.vtk"
echo.

echo "=========="
echo "===Test 61: transform with surface meshes"
echo "=========="
echo.
call "%batchDir%trekker_win.exe" convert "%test_data_dir%\L_LGN.vtk" "%out_dir%\ts_input.vtk" -v error
call "%batchDir%trekker_win.exe" fieldImport "%out_dir%\ts_input.vtk" "%out_dir%\inputs\vert_ones.int" VERTEX int 1 ones -v error
call "%batchDir%trekker_win.exe" transform "%out_dir%\ts_input.vtk" "%out_dir%\inputs\transform.txt" "%out_dir%\ts_txt.vtk" -v error
call "%batchDir%trekker_win.exe" transform "%out_dir%\ts_input.vtk" "%out_dir%\inputs\transform.mat" "%out_dir%\ts_mat.vtk" -v error
call "%batchDir%trekker_win.exe" transform "%out_dir%\ts_txt.vtk" "%out_dir%\inputs\transform.txt" "%out_dir%\ts_back.vtk" --invert -v error
call "%batchDir%trekker_win.exe" transform "%out_dir%\ts_input.vtk" "%out_dir%\inputs\reflection.txt" "%out_dir%\ts_reflect.vtk" -v error
call "%batchDir%trekker_win.exe" transform "%out_dir%\ts_reflect.vtk" "%out_dir%\inputs\reflection.txt" "%out_dir%\ts_reflect_back.vtk" --invert -v error
echo --- Bounding box of the input is -32.71 -22.36 -29.77 -16.88 -9.68 2.95 ---
python "%batchDir%check_output.py" bounds "%batchDir%trekker_win.exe" "%out_dir%\ts_txt.vtk" 26.88 39.77 -52.71 -42.36 20.32 32.95
python "%batchDir%check_output.py" bounds "%batchDir%trekker_win.exe" "%out_dir%\ts_reflect.vtk" 32.36 42.71 -49.77 -36.88 20.32 32.95
python "%batchDir%check_output.py" bounds "%batchDir%trekker_win.exe" "%out_dir%\ts_back.vtk" -32.71 -22.36 -29.77 -16.88 -9.68 2.95
python "%batchDir%check_output.py" bounds "%batchDir%trekker_win.exe" "%out_dir%\ts_reflect_back.vtk" -32.71 -22.36 -29.77 -16.88 -9.68 2.95
python "%batchDir%check_output.py" same "%out_dir%\ts_txt.vtk" "%out_dir%\ts_mat.vtk"
python "%batchDir%check_output.py" vertices "%batchDir%trekker_win.exe" "%out_dir%\ts_txt.vtk" 402
echo --- Volume should stay positive after a reflection ---
python "%batchDir%check_output.py" volume "%batchDir%trekker_win.exe" "%out_dir%\ts_reflect.vtk" 455 459
python "%batchDir%check_output.py" volume "%batchDir%trekker_win.exe" "%out_dir%\ts_txt.vtk" 455 459
echo --- Fields should be kept ---
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" fieldExport "%out_dir%\ts_txt.vtk" "%out_dir%\ts_ones.csv" --fields ones --skipFieldNames
python "%batchDir%check_output.py" lines "%out_dir%\ts_ones.csv" 402
echo --- Other formats and errors ---
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" transform "%out_dir%\ts_input.vtk" "%out_dir%\inputs\transform.txt" "%out_dir%\ts_txt.gii"
python "%batchDir%check_output.py" bounds "%batchDir%trekker_win.exe" "%out_dir%\ts_txt.gii" 26.88 39.77 -52.71 -42.36 20.32 32.95
python "%batchDir%check_output.py" message "only vtk/gii are supported" "%batchDir%trekker_win.exe" transform "%out_dir%\ts_input.vtk" "%out_dir%\inputs\transform.txt" "%out_dir%\ts_bad.tck"
python "%batchDir%check_output.py" message "is also an input" "%batchDir%trekker_win.exe" transform "%out_dir%\ts_input.vtk" "%out_dir%\inputs\transform.txt" "%out_dir%\ts_input.vtk" -f
python "%batchDir%check_output.py" message "valid transform" "%batchDir%trekker_win.exe" transform "%out_dir%\ts_input.vtk" "%out_dir%\inputs\transform_invalid.txt" "%out_dir%\ts_bad.vtk"
python "%batchDir%check_output.py" message "valid transform" "%batchDir%trekker_win.exe" transform "%test_data_dir%\random_1K.vtk" "%out_dir%\inputs\transform_invalid.txt" "%out_dir%\ts_bad.vtk"
python "%batchDir%check_output.py" message "valid transform" "%batchDir%trekker_win.exe" transform "%test_data_dir%\random_1K.vtk" "%out_dir%\inputs\vert_ones.int" "%out_dir%\ts_bad.vtk"
python "%batchDir%check_output.py" missing "%out_dir%\ts_bad.vtk"
echo.

echo "=========="
echo "===Test 62: prepSuperpeaks"
echo "=========="
echo.
echo --- Both hemispheres from a Freesurfer folder ---
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" prepSuperpeaks "%out_dir%\inputs\fs" --out_labels "%out_dir%\ps_labels.nii.gz" --out_dist "%out_dir%\ps_dist.nii.gz" --out_depth "%out_dir%\ps_depth.nii.gz" --out_superpeaks "%out_dir%\ps_peaks.nii.gz" --out_WM_surf "%out_dir%\ps_WM.vtk" --out_deepWM_surf "%out_dir%\ps_deepWM.vtk"
python "%batchDir%check_output.py" sum "%out_dir%\ps_labels.nii.gz" 50000 51000
python "%batchDir%check_output.py" sum "%out_dir%\ps_dist.nii.gz" 86500 87500
python "%batchDir%check_output.py" exists "%out_dir%\ps_depth.nii.gz" "%out_dir%\ps_peaks.nii.gz"
python "%batchDir%check_output.py" vertices "%batchDir%trekker_win.exe" "%out_dir%\ps_WM.vtk" 7800 8600
python "%batchDir%check_output.py" vertices "%batchDir%trekker_win.exe" "%out_dir%\ps_deepWM.vtk" 7100 7900
echo --- Single surface, which has half of the sums ---
python "%batchDir%check_output.py" runs "%batchDir%trekker_win.exe" prepSuperpeaks --inp_surface "%out_dir%\inputs\fs\surf\lh.white" --inp_ref_image "%out_dir%\inputs\fs\mri\orig.mgz" --inp_labels "%out_dir%\inputs\fs\label\lh.cortex.label" --out_labels "%out_dir%\ps_lh_labels.nii.gz" --out_dist "%out_dir%\ps_lh_dist.nii.gz"
python "%batchDir%check_output.py" sum "%out_dir%\ps_lh_labels.nii.gz" 25000 25500
python "%batchDir%check_output.py" sum "%out_dir%\ps_lh_dist.nii.gz" 43250 43750
echo --- Errors ---
python "%batchDir%check_output.py" message "No output specified" "%batchDir%trekker_win.exe" prepSuperpeaks "%out_dir%\inputs\fs"
python "%batchDir%check_output.py" message "already exists" "%batchDir%trekker_win.exe" prepSuperpeaks "%out_dir%\inputs\fs" --out_dist "%out_dir%\ps_dist.nii.gz"
python "%batchDir%check_output.py" message "Required file not found" "%batchDir%trekker_win.exe" prepSuperpeaks "%out_dir%\inputs" --out_labels "%out_dir%\ps_bad.nii.gz"
python "%batchDir%check_output.py" message "does not match the surface mesh" "%batchDir%trekker_win.exe" prepSuperpeaks --inp_surface "%out_dir%\inputs\fs\surf\lh.white" --inp_ref_image "%out_dir%\inputs\fs\mri\orig.mgz" --inp_labels "%out_dir%\inputs\bad.label" --out_labels "%out_dir%\ps_bad.nii.gz"
python "%batchDir%check_output.py" message "Reference image must be" "%batchDir%trekker_win.exe" prepSuperpeaks --inp_surface "%out_dir%\inputs\fs\surf\lh.white" --inp_ref_image "%out_dir%\ps_dist.nii.gz" --inp_labels "%out_dir%\inputs\fs\label\lh.cortex.label" --out_labels "%out_dir%\ps_bad.nii.gz"
python "%batchDir%check_output.py" message "Requires either Freesurfer directory" "%batchDir%trekker_win.exe" prepSuperpeaks --inp_surface "%out_dir%\inputs\fs\surf\lh.white" --out_labels "%out_dir%\ps_bad.nii.gz"
python "%batchDir%check_output.py" missing "%out_dir%\ps_bad.nii.gz"
echo.

echo "=========="
echo "===Test 63: prepXact with missing Freesurfer files"
echo "=========="
echo.
echo --- aparc+aseg.mgz is missing ---
python "%batchDir%check_output.py" message "aparc+aseg.mgz was not found" "%batchDir%trekker_win.exe" prepXact "%out_dir%\inputs" "%out_dir%\px_bad.vtk" --out_l_wm "%out_dir%\px_bad_l_wm.vtk"
echo --- Cortical surfaces are missing ---
python "%batchDir%check_output.py" message "lh.pial was not found" "%batchDir%trekker_win.exe" prepXact "%out_dir%\inputs\fs" "%out_dir%\px_bad.vtk" --out_l_wm "%out_dir%\px_bad_l_wm.vtk"
python "%batchDir%check_output.py" message "rh.aparc.annot was not found" "%batchDir%trekker_win.exe" prepXact "%out_dir%\inputs\fs" "%out_dir%\px_bad.vtk" --out_l_wm "%out_dir%\px_bad_l_wm.vtk"
echo --- Nothing is written ---
python "%batchDir%check_output.py" missing "%out_dir%\px_bad.vtk"
python "%batchDir%check_output.py" missing "%out_dir%\px_bad_l_wm.vtk"
echo.

echo "=========="
echo "===Completed tests"
echo "=========="
echo.

exit 0
