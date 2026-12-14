#!/bin/sh
# Run against the absolute path of a multithreaded XSB executable.
set -eu
xsb=${1:?expected an MT XSB executable}
cd "$(dirname "$0")"
for case in index_transition index_reclaim dynamic_gc_counter_threads private_delcf_threads dynamic_predicate_state table_property_flags trie_hash_retirement; do
    entries="test test_long"
    if [ "$case" = index_transition ]; then entries=test; fi
    for entry in $entries; do
        marker=${case}_ok
        if [ "$entry" = test_long ]; then marker=${case}_long_ok; fi
        python3 ../run_verified.py --timeout 360 --expect "$marker" --forbid '!!! deleting improper sob' --forbid 'Error (thread ' -- \
            "$xsb" --noprompt --quietload --nobanner --max_threads 17 \
            -e "catch(((compile(mt_test_support),compile($case),[$case],$case:$entry) -> halt(0) ; halt(1)), E, (writeln(E),halt(1)))."
    done
done
