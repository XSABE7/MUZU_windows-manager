#!/usr/bin/env bash
# this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen and  peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

set -euo pipefail

echo "================================================="
echo "       MUZUwm Automated Test & Benchmark         "
echo "================================================="

echo "1. Running Unit Tests..."
make -s tests muzuwm
./test_atoms
./test_struts
xvfb-run -a ./test_snap_preview
./test_layout
./test_client_props
./test_ewmh
./test_monitors
./test_workspace
./test_config_rules
./test_config_gen
xvfb-run -a ./test_theme
xvfb-run -a ./test_obrender
xvfb-run -a ./test_frame
xvfb-run -a ./test_framerender
./test_text_render
xvfb-run -a ./test_menu
xvfb-run -a ./test_alttab
./test_bsp
./test_wm_sync
./test_moveresize
./test_startup_notify
./test_ping
./test_wm_selection
./test_colormap
./test_session
./test_xi2
./test_ipc
python3 -m unittest tests/test_muzu_cli.py -v
python3 -m unittest tests/test_settings_gui.py -v
bash tests/test_session_install.sh
echo "--> All Unit Tests & Verification Passed!"

echo ""
echo "2. Running Xvfb ASan+UBSan Integration Suite..."
bash tests/test_integration_xvfb.sh

echo ""
echo "================================================="
echo "           ALL TESTS PASSED CLEANLY              "
echo "================================================="
exit 0
