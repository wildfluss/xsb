#!/bin/sh
set -eu
xsb=${1:?expected an absolute path to an MT XSB executable}
cd "$(dirname "$0")"
run_test() {
    module=$1
    entry=$2
    shift 2
    python3 ../run_verified.py --timeout 360 --expect heap_gc_test_ok -- \
        "$xsb" --noprompt --quietload --nobanner "$@" \
        -e "catch(((compile(mt_test_support),compile($module),[$module],$module:$entry) -> writeln(heap_gc_test_ok),halt(0) ; halt(1)), E, (writeln(E),halt(1)))."
}
for collector in copying sliding indirection; do
    run_test chain_gc_threads test --max_threads 8 --max_mqueues 128 -g "$collector"
done
for entry in test_mt test_long; do
    run_test chain_gc_threads "$entry" --max_threads 8 --max_mqueues 128
done
for entry in test test_long test_unify_depth test_mixed_modes; do
    run_test gc_threads "$entry" --max_threads 16
done
