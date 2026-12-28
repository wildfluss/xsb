#! /bin/sh

echo "-------------------------------------------------------"
echo "--- Running retract_tests/test.sh                   ---"
echo "-------------------------------------------------------"

XEMU=$1
options=$2


#---------------------------------------
# Assert and retract tests.
#---------------------------------------
    # XEMU and options must be together in quotes
../gentest.sh "$XEMU $options" testretract "test."
#---------------------------------------
../gentest.sh "$XEMU $options" boyer_assert "boyer."
#---------------------------------------
../gentest.sh "$XEMU $options" load_backsuite "test."
../gentest.sh "$XEMU $options" test_storage_reclaim "test."
# On Windows XSB ends lines with a carriage return, which must be removed.
case "$($XEMU --noprompt --nobanner --quietload --nofeedback -e "xsb_configuration(engine_mode,M),writeln(M),halt." | tr -d '\r')" in
    slg-wam) ../gentest.sh "$XEMU $options" test_assert_trie_gc "test."
	../gentest.sh "$XEMU $options" test_trie_retract_attv "test." ;;
    multi-threading) ;;
    *) echo "retract_tests/test_assert_trie_gc differ!!! unknown engine mode"; exit 1 ;;
esac
#---------------------------------------
../gentest.sh "$XEMU $options" test_retract_gc "test."
#---------------------------------------
../gentest.sh "$XEMU $options" test_retr_gc_noind "test."
#---------------------------------------
../gentest.sh "$XEMU $options" test_retr_gc_fancy "test."
#---------------------------------------
../gentest.sh "$XEMU $options" test_retra_gc "test."
#---------------------------------------
../gentest.sh "$XEMU $options" test_retra_gc_noind "test."
#---------------------------------------
../gentest.sh "$XEMU $options" test_retra_gc_fancy "test."
#---------------------------------------
../gentest.sh "$XEMU $options" test_retra_gc_nongen_fancy "test."
#---------------------------------------
    # Heap gc and expansion during lookups in trie-indexed code.
../gentest.sh "$XEMU $options" test_trie_heap_gc "test."
../gentest.sh "$XEMU $options -g sliding" test_trie_heap_gc "test."
../gentest.sh "$XEMU $options -g copying" test_trie_heap_gc "test."
../gentest.sh "$XEMU $options -g none" test_trie_heap_gc "test."
#---------------------------------------
