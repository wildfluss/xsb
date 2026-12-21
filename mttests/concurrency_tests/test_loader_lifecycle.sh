#!/bin/sh
# Run with an ordinary MT engine. Optionally supply the compiled
# mttests/prolog_tests/ccall_halt_threads.c fixture built against that engine.
# From the repository root on macOS, set cfg to the absolute MT configuration
# directory and fixture to the desired absolute output path, then build with:
#   cc -I"$cfg" -IXSB/emu -IXSB/prolog_includes mttests/prolog_tests/ccall_halt_threads.c \
#      -L"$cfg/bin" -Wl,-rpath,"$cfg/bin" -lxsb -o "$fixture"
# If otool -L lists the bare libxsb.jnilib install name, run:
#   install_name_tool -change libxsb.jnilib @rpath/libxsb.jnilib "$fixture"
#   codesign -s - --force "$fixture"
set -eu
if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "Usage: $0 /absolute/path/to/mt-xsb [/absolute/path/to/ccall_halt_threads]" >&2
    exit 2
fi
xsb=$1
cd "$(dirname "$0")"
python=${XSB_MT_PYTHON:-python3}

check_goal() {
    module=$1
    goal=$2
    marker=$3
    "$python" ../run_verified.py --timeout 120 --expect "$marker" -- \
        "$xsb" --noprompt --quietload --nobanner --max_threads 16 \
        -e "catch(((compile(mt_test_support),compile($module),[$module],$goal) -> halt(0) ; halt(1)), E, (writeln(E),halt(1)))."
}

for module in autoload_directory autoload_initialization ensure_loaded_threads \
              loading_stack preprocessor_state_threads; do
    check_goal "$module" "$module:test" "${module}_ok"
    check_goal "$module" "$module:test_long" "${module}_long_ok"
done
check_goal exception_call_cleanup test exception_call_cleanup_ok
check_goal overlap_min overlap_min:test overlap_min_ok
check_goal overlap_min overlap_min:test_alias overlap_alias_ok
check_goal overlap_min overlap_min:test_long overlap_alias_long_ok
"$python" ../run_verified.py --timeout 150 --expect native_join_cleanup_ok -- \
    "$python" test_native_join.py "$xsb"

if [ "$#" -eq 2 ]; then
    for mode in test test_long test_injected; do
        "$python" ../run_verified.py --timeout 150 --expect "ccall_halt_${mode}_verified" -- \
            "$python" test_ccall_halt.py "$xsb" "$2" "$mode"
    done
fi
