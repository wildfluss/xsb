#!/bin/sh
# Compare legacy, fresh direct, and cached PITA loads using Prolog and gentest.sh.
# Usage: ./test_term_expansion.sh /path/to/XSB/bin/xsb [log-directory]
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "Usage: $0 /path/to/XSB/bin/xsb [log-directory]" >&2
    exit 2
fi

pita_package_dir=$(CDPATH= cd "$(dirname "$0")" && pwd)
pita_xsb_bin=$(command -v "$1")
pita_xsb_bin=$(CDPATH= cd "$(dirname "$pita_xsb_bin")" && pwd)/$(basename "$pita_xsb_bin")
pita_test_dir=$(mktemp -d "${TMPDIR:-/tmp}/xsb-pita-expansion.XXXXXX")
trap 'rm -rf "$pita_test_dir"' 0
trap 'exit 1' 1 2 3 15

if [ "$#" -eq 2 ]; then
    mkdir -p "$2"
    pita_log_dir=$(CDPATH= cd "$2" && pwd)
else
    pita_log_dir=$(mktemp -d "${TMPDIR:-/tmp}/xsb-pita-logs.XXXXXX")
fi
PITA_TEST_SOURCE=$pita_package_dir
PITA_TEST_XSB=$pita_xsb_bin
export PITA_TEST_SOURCE PITA_TEST_XSB

# gentest.sh expands its emulator argument as words.  A relative wrapper keeps
# executable paths containing spaces out of that argument.
cat > "$pita_test_dir/xsb" <<'EOF'
#!/bin/sh
exec "$PITA_TEST_XSB" "$@"
EOF
chmod +x "$pita_test_dir/xsb"

for pita_mode in legacy direct; do
    mkdir -p "$pita_test_dir/$pita_mode/examples"
    cp "$pita_package_dir/testpita.pl" "$pita_package_dir/test_pita.pl" \
       "$pita_test_dir/$pita_mode/"
    cp "$pita_package_dir/test_term_expansion.P" \
       "$pita_test_dir/$pita_mode/test_term_expansion.pl"
done
mkdir "$pita_test_dir/focused"
# Use a private name so gentest cannot find the installed package's helper.
cp "$pita_package_dir/test_term_expansion.P" "$pita_test_dir/pita_expansion_check.P"
cp "$pita_package_dir/test_term_expansion_old" "$pita_test_dir/pita_expansion_check_old"

run_session() {
    if ! (cd "$pita_test_dir/$2" &&
        "$pita_xsb_bin" --nobanner --noprompt --quietload --nofeedback -e \
        "catch(((['./testpita.pl','./test_term_expansion.pl'],$3)->writeln(pita_session_passed),halt;halt(1)),E,(write_canonical(E),nl,halt(1)))."
    ) > "$pita_log_dir/$1.log" 2>&1; then
        cat "$pita_log_dir/$1.log"
        return 1
    fi
    # XSB can return zero after a top-level error; require completed test goals.
    if ! grep -qx pita_session_passed "$pita_log_dir/$1.log"; then
        cat "$pita_log_dir/$1.log"
        return 1
    fi
}

# XSB replaces an object on recompilation. Check its identity for each source.
model_objects() (
    cd "$pita_test_dir/direct/examples"
    for model in *.pl; do
        ls -di "${model%.pl}.xwam" || exit 1
    done
)

run_session legacy legacy 'expansion_prepare_examples,expansion_results(legacy,answers)'
run_session direct direct 'expansion_prepare_examples,expansion_results(direct,answers)'
model_objects > "$pita_test_dir/fresh_objects"
run_session cached direct 'expansion_results(direct,cached_answers)'
model_objects > "$pita_test_dir/cached_objects"
if ! cmp "$pita_test_dir/fresh_objects" "$pita_test_dir/cached_objects"; then
    echo "Cached consultation replaced a model object" >&2
    exit 1
fi

(
    cd "$pita_test_dir"
    "$pita_xsb_bin" --nobanner --noprompt --quietload --nofeedback -e \
        "catch(((['./pita_expansion_check.P'],expansion_prepare_focus)->halt;halt(1)),E,(write_canonical(E),nl,halt(1)))."
    sh "$pita_package_dir/../../../xsbtests/gentest.sh" \
        './xsb --nobanner --quietload' pita_expansion_check 'test.'
) > "$pita_log_dir/regression.log" 2>&1

if [ -f "$pita_test_dir/pita_expansion_check_new" ] || \
   ! grep -q '/pita_expansion_check tested$' "$pita_log_dir/regression.log"; then
    cat "$pita_log_dir/regression.log"
    exit 1
fi
if [ -n "$(find "$pita_test_dir/direct" -name '*.P' -print)" ] || \
   [ -n "$(find "$pita_test_dir/focused" -name '*.P' ! -name ordinary.P -print)" ]; then
    echo "Direct loading generated intermediate .P source" >&2
    exit 1
fi

echo "PITA legacy, direct, cached, and focused regressions passed."
echo "Logs: $pita_log_dir"
