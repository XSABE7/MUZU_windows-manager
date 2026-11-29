#!/usr/bin/env bash
set -euo pipefail

echo "================================================="
echo "       MUZUwm Automated Test & Benchmark         "
echo "================================================="

echo "1. Running Unit Tests..."
make -s tests muzuwm
./test_atoms
./test_struts
./test_titlebar
./test_snap_preview
./test_layout
./test_client_props
./test_ewmh
./test_monitors
./test_workspace
./test_config_rules
./test_menu
./test_alttab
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
