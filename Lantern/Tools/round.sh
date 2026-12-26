# compile, re-import what changed, take pictures, play itself through. Run from Tools' parent folder.
cd "$(dirname "$0")/.."; cmd //c "Tools\\build.bat" >/dev/null; if ! grep -q "Result: Succeeded" Tools/build.log; then grep error Tools/build.log | cut -c60-300 | head; echo ROUND BUILD FAILED; exit 1; fi; echo built $(date +%T)
if [ -n "$SETUP" ]; then cmd //c "Tools\\setup.bat" >/dev/null; cat Tools/setup_result.txt; echo imported $(date +%T); fi
rm -rf Saved/Look Saved/T1; mkdir -p Saved/Look Saved/T1
timeout 280 cmd //c "Tools\\selftest.bat look" >/dev/null; mv Saved/LanternTest/*.png Saved/Look/; grep -v ^PASS Saved/LanternTest/result.txt; echo pictures $(date +%T)
timeout 480 cmd //c "Tools\\selftest.bat" >/dev/null; mv Saved/LanternTest/*.png Saved/T1/; grep -v ^PASS Saved/LanternTest/result.txt; P=$(cygpath -m "$PWD")
powershell -ExecutionPolicy Bypass -File Tools/sheet.ps1 "$P/Saved/Look" "look_*.png" "$P/Saved/look.jpg" 3 660; powershell -ExecutionPolicy Bypass -File Tools/sheet.ps1 "$P/Saved/T1" "*.png" "$P/Saved/t1.jpg" 3 660; echo ROUND DONE $(date +%T)
