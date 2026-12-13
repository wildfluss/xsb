#!/bin/sh
# Use an MT engine built with -DXSB_QUEUE_AUDIT and pass its absolute path.
set -eu

if [ "$#" -lt 1 ]; then
    echo "Usage: $0 /absolute/path/to/audited-xsb" >&2
    exit 2
fi
xsb=$1
cd "$(dirname "$0")"
for case in signal_race_threads signal_capacity_threads; do
    python3 ../run_verified.py --timeout 120 --forbid 'Error (thread ' --expect "${case}_ok" -- \
        "$xsb" --noprompt --quietload --nobanner --max_threads 8 \
        -e "catch(((compile(mt_test_support),compile(lifetime_threads),compile($case),[$case],$case:test) -> halt(0) ; halt(1)), E, (writeln(E),halt(1)))."
done

# With two slots available to workers, creation must reuse the retired slot.
for entry in test test_long; do
    marker=private_queue_reuse_ok
    if [ "$entry" = test_long ]; then marker=private_queue_reuse_long_ok; fi
    python3 ../run_verified.py --timeout 120 --forbid 'Error (thread ' --expect "$marker" -- \
        "$xsb" --noprompt --quietload --nobanner --max_threads 3 --max_mqueues 128 \
        -e "catch(((compile(mt_test_support),compile(private_queue_reuse),[private_queue_reuse],private_queue_reuse:$entry) -> halt(0) ; halt(1)), E, (writeln(E),halt(1)))."
done

for case in socket_threads socket_recovery; do
    for entry in test test_long; do
        marker=${case}_ok
        if [ "$case" = socket_recovery ] && [ "$entry" = test_long ]; then
            marker=socket_recovery_long_ok
        fi
        python3 ../run_verified.py --timeout 120 --forbid 'Error (thread ' --expect "$marker" -- \
            "$xsb" --noprompt --quietload --nobanner --max_threads 40 --max_mqueues 128 \
            -e "catch(((compile(mt_test_support),compile($case),[$case],$case:$entry) -> halt(0) ; halt(1)), E, (writeln(E),halt(1)))."
    done
done
