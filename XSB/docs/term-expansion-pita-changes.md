# Direct PITA loading and scoped term expansion: implementation record

The implementation follows [the agreed plan](term-expansion-pita-plan.md).
It adds an opt-in compiler interface and uses that interface to load PITA
programs without writing intermediate Prolog source.

## Loading a PITA source directly

Load the PITA provider before compiling a client:

```prolog
?- [pita].
```

The library declaration in the shipped examples selects PITA for the source
being compiled. For example, save this model as `my_coin.pl`.

```prolog
:- use_module(library(pita)).
:- begin_lpad.

heads(Coin):0.5 ; tails(Coin):0.5 :- toss(Coin), \+ biased(Coin).
heads(Coin):0.6 ; tails(Coin):0.4 :- toss(Coin), biased(Coin).
fair(Coin):0.9 ; biased(Coin):0.1.
toss(coin).

:- end_lpad.
```

Then consult the original source:

```prolog
?- ['my_coin.pl'].
?- pita:prob(my_coin:heads(coin), P).
P = 0.51.
```

The compiler transforms the program in memory and can write `my_coin.xwam`.
It does not create `my_coin.P`. The target module is named after the source
file, just as for PITA's existing generated program. The PITA marker
`:- pita.` and SWI compatibility directives may follow the library declaration.
Use `begin_lpad` / `end_lpad`, or the equivalent `begin_plp` / `end_plp`
markers, to delimit probabilistic clauses.

The existing `pita:load/1` and `pita:parse/2` paths still write translated source
when explicitly requested. This change does not register `.cpl` as a new native
XSB source extension. Direct consultation initially targets `.pl` and `.P`.

## General scoped expansion interface

### Selecting a provider

For a loaded module that exports `term_expansion/3`, any of these source
declarations selects its expander for subsequent terms.

```prolog
:- use_module(library(my_expander)).
:- use_module(library(my_expander), [term_expansion/3]).
:- import term_expansion/3 from my_expander.
```

The one-argument library form selects the compiler extension. Selective
imports retain the normal runtime bindings for all listed predicates. For
example, `:- import prob/2 from pita.` lets ordinary Prolog call PITA's query
API. Importing the hook under a different local name makes it available for
manual calls. Discovery uses the local name `term_expansion/3`.
XSB resolves the provider from the source currently being parsed, so
removing a hook import takes effect when recompiling a loaded client.

The explicit directive `:- use_term_expansion(Provider).` also selects an
already loaded module by name. Its callback is

```prolog
term_expansion(+Input, -Output, +Context).
```

Providers should export this predicate. The callback must already be defined;
selection does not compile or load the provider. This makes compiler
dependencies explicit and avoids recursively invoking XSB's compiler while its
options and symbol tables are in use. Preload any provider dependencies that
would otherwise need source compilation as well. Attempted nested compilation
while a scoped provider is active raises a permission error before compiler
initialization overwrites the outer compilation's state.

Selection takes effect for following source items in this compilation.
Included files share its providers. A selection made inside an included file
also lasts until the enclosing source finishes. Selecting the same provider
again in one session is harmless and does not initialize it again. The
compiler handles declarations that select a provider before dispatching
source terms to provider callbacks.

Multiple providers are ordered alternatives, in selection order. The first
successful callback determines the expansion. If all providers fail, XSB runs
its existing `usermod:term_expansion/2` hook and standard DCG fallback. Output is
parsed directly; it is not recursively offered to the other providers or to
DCG expansion. This retains the existing first-success style and does not
introduce transformation priorities or a Ciao/SWI transformation pipeline.

`Output` may be one source item, a proper list of source items, or `[]`.
Returning `[]` consumes an item. Variables within clauses are normal Prolog
variables; an unbound output item or an improper output list is an error.
Variables in distinct generated list items are separated before parsing,
including lists generated during provider initialization.

For a small example, `my_expander.P` can contain:

```prolog
:- module(my_expander, [term_expansion/3]).
term_expansion(marked(X), ordinary(X), _Context).
```

A separate `client.P` can then contain:

```prolog
:- export ordinary/1.
:- use_term_expansion(my_expander).
marked(a).
```

Load `my_expander` before compiling `client`; the resulting program answers
`client:ordinary(a)`. A provider that has no initialization work can simply
fail on the synthetic `begin_of_file` item, as this example does.

### Context

Import the accessors from `term_exp`:

```prolog
:- import expansion_context/3, prolog_load_context/2 from term_exp.
```

`expansion_context(Context, Key, Value)` obtains information from the callback's
context. `prolog_load_context(Key, Value)` obtains it from the active parser
session and fails outside that session.

| Key | Value |
| --- | --- |
| `session` | Opaque identifier for this parser invocation; suitable for indexing temporary provider state |
| `module` | Target module name passed to the compiler's parser |
| `source` | Main source filename for the compilation |
| `file` | Physical file currently being parsed, including a header or included file |

Filename atoms retain the compiler's spelling and can be relative. This is a
small XSB interface; it does not implement all SWI `prolog_load_context/2` keys
or promise SWI's absolute-path behavior. The module key identifies the
compiler's target; selecting a provider does not itself make a global source
file a named runtime module. Ordinary exports/module declarations, or the
provider's generated declarations, determine that as before.

XSB's structure-symbol-based module semantics continue to apply to input
terms. The interface does not erase module identities. For syntax whose name
can also be exported as a runtime predicate, providers may need to inspect
`functor/3` and `arg/3` rather than assume a direct pattern has the same symbol
identity after other modules have loaded. The independent test provider
demonstrates this case.

### Lifecycle

- On first selection, the provider receives `begin_of_file` with the current
  context. This is an initialization event at selection, not an event at every
  physical file opening. Successful output is parsed like other generated
  items; failure generates nothing.
- Each physical `end_of_file` is offered as an input item. Compare `source`
  and `file` to distinguish completion of an included file from completion of
  the main source. Return generated support items without appending an EOF
  sentinel to their list. Returning `end_of_file` unchanged retains the default
  termination behavior.
- An optional exported `term_expansion_cleanup(Context)` callback runs when
  parsing ends, including failure and exceptions. It should remove temporary
  state indexed by `session`. Cleanup failure is ignored; cleanup exceptions
  are propagated after all providers have had their cleanup attempted and the
  compiler's expansion state has been removed.
- Main-source preprocessing restarts clean up and deselect providers before
  rereading the source. Providers are initialized again when their directives
  are reread. The parser session identifier remains the same for that restart.
- A preprocessing restart of an included file while a provider is active raises
  a permission error: arbitrary outer provider state cannot be rolled back
  safely. Put preprocessing configuration before provider activation.

The provider interface applies to ordinary source compilation and consultation.
The standalone `standard:expand_term/2` interface and dynamic/canonical loading
APIs retain their existing behavior. This is not yet a universal interface for
every XSB program-loading path.

As with other compile-time transformations, changing a provider does not
automatically invalidate already compiled clients. Recompile those clients to
apply changed transformation rules.

## PITA implementation

PITA now exposes `term_expansion/3` and `term_expansion_cleanup/1` through its
package facade. Its adapter buffers source terms by parser session. Reader
directives such as `include/1`, `op/3`, and `compiler_options/1` pass through to
the compiler immediately. Included clauses enter the same buffer, and included
EOF does not finalize the program.

At main-source EOF, `pita_program_terms/3` returns the translated program,
including imports, exports, runtime settings/state, table/dynamic declarations,
translated clauses, and zero-probability support clauses. The legacy file
translator uses this same operation and writes the resulting terms. Translation
is deterministic so temporary PITA loading context is cleaned before the caller
continues. Streams and temporary translation/adapter state have cleanup handlers.

This deliberately retains PITA's batch translation, supported modes, and legacy
directive processing. It does not redesign PITA's runtime module assumptions,
table management, or its handling of arbitrary library-loading directives.
Providers and source directives must not trigger recursive source compilation.
PITA's global table abolition and some `usermod` assumptions still need review
before integration with ErgoAI. Native probabilistic ErgoAI syntax is outside
this change.

## Validation and reproduction

Validation uses disposable trees under
`/tmp/xsb-term-expansion-L4CIyo/{baseline,candidate}`. The shared workspace's
existing macOS artifacts, Windows configuration edits, and CUDD-generated-file
edits were not rebuilt or overwritten. The engine configuration is sequential
Linux/aarch64; multithreaded execution has not been tested.

The initial build command, run in the baseline's `XSB/build`, was:

```sh
./configure --with-pita
./makexsb
```

The sandbox initially lacked Autoconf/Automake/Libtool. The top-level configure
script continued despite CUDD's failed build, which the initial PITA load exposed
as `cannot find -lcudd`. After installing those tools with the system package
manager, CUDD was built in the disposable tree:

```sh
autoreconf -fi
./configure CFLAGS='-Wall -Wextra -g -O3 -fPIC'
make -j2
```

The build also reports an absent `packages/pita/configure` script and unavailable
Janus Python configuration. CUDD's static library and PITA's foreign module were
verified by successful PITA inference, not just the configure exit code.

The first milestone used a disposable global hook to call the factored PITA
translator. Consulting `coin.pl` returned 0.51 and produced `coin.xwam` with no
`coin.P`. This established that direct loading itself does not require changing
XSB's global hook semantics. That temporary hook is not installed by PITA.

The changed `term_exp`, `parse`, and `compile` modules were bootstrapped using the
unchanged baseline compiler into the candidate tree, then tested in fresh
candidate processes. Generated `.xwam` files are not source changes.

`XSB/Makefile` now bootstraps `syslib/term_exp` before rebuilding `cmplib`, so
normal builds can start from the distribution's older compiled objects. This
was verified by restoring the baseline's three old `.xwam` files into the
candidate tree and running:

```sh
make XSB=/path/to/XSB/bin/xsb
```

That standard build completed without compiler warnings, and the independent
expansion and comparative PITA tests passed against its optimized system-module
objects. Explicit imports for `dynamic/1` and the predicate-indicator symbols
are required for that build mode.

Run the existing enabled PITA suite in `XSB/packages/pita`:

```prolog
?- [testpita].
?- test_pita_xsb.
```

Run the comparative test driver from the repository root:

```sh
XSB/packages/pita/test_term_expansion.sh /path/to/XSB/bin/xsb /tmp/pita-expansion-logs
```

The shell driver tests unchanged copies of the enabled examples. Its
Prolog companion reuses the existing harness's `run/1` checks and records each
query's structured answer. The same queries run through legacy translation,
fresh direct consultation, and cached consultation in separate XSB processes.
The Prolog comparator checks all 51 answers with relative tolerance `1e-10` and
absolute tolerance `1e-12`; `numbervars/3` normalizes any unbound plotting
arguments. No Python installation or parsing of printed query text is needed.

The remaining comparisons and focused checks use `gentest.sh` and the new
`test_term_expansion_old` reference, following the existing XSB test convention.
They check 0.51/0.49/0.6 coin probabilities at `1e-9`, a zero-probability query,
includes, recovery after a translation exception, the explicit selector, and
an ordinary module that imports only `prob/2`. Another module defines its own
LPAD delimiters to check that preloading PITA leaves other languages usable.
The shell driver checks that every model produced a bytecode object, that
cached consultation reused those objects, and that direct loading created
no intermediate `.P` source. The optional second argument sets the log directory.
By default the runner retains the logs in a temporary directory and removes
test sources and bytecode after the run. The existing harness's commented-out modes remain commented out;
these results do not claim coverage of every PITA feature.

The new `basic_tests/term_expansion.P` regression is included in the existing XSB
suite. It exercises multiple/empty outputs, provider order, duplicate selection,
legacy fallback, DCGs, includes, initialization output, preprocessing restarts,
invalid output, unavailable providers, prohibited nested compilation, and
cleanup (including an exception in one provider's cleanup).

Its 12 permanent fixtures represent the distinct provider modules, client
modules, and include boundaries. Nine failing programs are generated as
temporary source files instead of being checked in separately. The `_old` file
contains each named outcome and each expected error category, rather than one
overall success message. Only exception stack traces and temporary filenames
are normalized; an unexpected exception category fails the reference comparison.

Full baseline and candidate suite command, run from their `xsbtests` directories:

```sh
./testsuite.sh /path/to/XSB
```

Both full runs reported the same three distinct Janus test differences:
`janus_tests/test_janus_plg`, `janus_tests/test_py_pp`, and
`janus_tests/jns_return_gc` (the last is exercised repeatedly). Janus is not
configured in this environment. No other differences appeared in the first
candidate full run, and the new expansion regression passed. Final validation
after the last review changes and the standard bootstrap build confirmed the
same baseline differences.

Final results (2026-12-03):

| Check | Result |
| --- | --- |
| Global-hook direct-loading prototype | Passed; coin probability 0.51; no generated `.P` |
| Existing enabled PITA tests, baseline and changed code | Passed |
| Legacy/direct/cached PITA comparison | All 51 query answers match within the stated tolerances in each mode |
| Focused PITA probability, includes, zero result, error recovery, isolation | Passed |
| Independent scoped expansion regression | Passed through `gentest.sh`, including the included-file restart rejection and cleanup |
| Multiple scoped providers followed by PITA in the same process | Passed; the original provider also works again afterward |
| Standard make bootstrap from older compiler/runtime objects | Passed; no compiler warnings |
| Full XSB regression suite | Same three Janus differences as baseline; no new differences |
| XSB suite with unavailable Janus excluded | Passed; MiniZinc's examples were skipped because its executable is unavailable |

The successful available-suite command was:

```sh
./testsuite.sh -exclude janus_tests /path/to/XSB
```

The included-file restart rejection was also exercised in the final focused
`gentest.sh` run, followed by a successful main-source restart and normal load
in that same XSB process. Test expectation files were not changed to hide
baseline differences.

Retained sandbox-local evidence includes:

- `baseline-xsb-log.txt` and `baseline-failures.json`;
- `bootstrap-make-final.log`;
- `standard-build-full-xsb-tests.log` and `standard-build-full-xsb-log.txt`;
- `available-xsb-tests.log`;
- `final-focused-core.log` and `provider-coexistence.log`;
- `pita-validation-final-standard/{legacy,direct,cached,focused}.log`.

These files are under the temporary validation root named above. They are
sandbox artifacts; the commands and results in this document are the durable
record. Rebuild a local XSB installation with the updated sources before trying
the new directive there.

## Test-style revision (2026-12-08)

The test-only revision reduces the core fixture directory from 20 files to 12,
replaces fail-fast `must/2` and broad `expect_error/2` assertions with individual
reference-output checks, and replaces the standalone Python runner with a shell
driver, Prolog companion, and `_old` reference. Compiler and PITA implementation
code is unchanged by this revision.

The revised focused tests pass. A temporary fault that replaced an expected
instantiation error with a different exception was rejected by `gentest.sh`.
The Prolog comparator also rejected an answer changed from 0.51 to 0.52. These
faults were confined to disposable validation copies and are not source changes.

Validation logs for this revision are under `/tmp/xsb-test-style-jBWjK5`:

- `baseline-core.log` and `baseline-pita.log` record the preceding tests;
- `core-test.log` records the revised core regression;
- `wrong-error-category.log` and `comparison-negative/numeric-negative.log`
  record the negative controls;
- `pita-tests-final/{legacy,direct,cached,regression}.log` record the native PITA tests;
- `full-xsb-tests.log` and `full-xsb-log.txt` record the full XSB suite, which
  reproduced exactly the three original Janus differences and no new ones;
- `available-xsb-tests.log` records a passing run with Janus excluded; MiniZinc
  remained skipped because its executable is unavailable;
- `pita-default.log` records a passing invocation from the package directory
  using the default retained log directory.

The companion was also tested in the package's library-search location. The
driver explicitly loads its disposable copies, and the final `gentest.sh`
comparison uses a private filename to avoid accidentally selecting an installed
helper or cached client instead. No production compiler or PITA behavior changed
during this test cleanup.
