# Scoped term expansion and direct PITA loading

## Objective

Allow an explicitly enabled PITA program to be consulted as ordinary XSB
source, without writing an intermediate `.P` file. Preserve PITA's existing
file translator and XSB's existing `usermod:term_expansion/2` behavior.

This work implements the two milestones agreed in the discussion:

1. Prove direct PITA loading using the existing global expansion hook. Factor
   translation into reusable operations returning terms, and exercise the
   resulting program against the legacy loader.
2. Introduce a reusable, compilation-scoped expansion interface. Move the PITA
   adapter onto that interface, and test the interface independently of PITA.

## Design boundaries

- A source transformation still takes place, and XSB may still write `.xwam`
  bytecode. The intermediate Prolog source file is unnecessary.
- Each model selects its provider through a source import or an explicit
  expansion directive. Loading PITA makes the provider available.
- Compilation context must distinguish the target module, compilation source,
  and included file. Initialization, completion, and cleanup must have defined
  behavior, including failures and preprocessing restarts.
- Keep existing expansion and DCG behavior for programs that do not select a
  provider. Do not make arbitrary runtime directives execute during compilation.
- Start with sentence transformations. General priorities, recursive subterm
  rewriting, goal expansion, and native ErgoAI syntax are outside this change.
- A first implementation may require providers to be loaded before compiling
  their clients. Do not assume the compiler is reentrant when loading providers.

## Reference designs

XSB currently invokes `usermod:term_expansion/2` in `standard:expand_term/2`.
The compiler already accepts lists of generated terms and expands physical EOF.
PITA's `parse/3` separately initializes translation, assembles declarations and
support clauses, writes a `.P` file, and then consults that file.

SWI's PITA uses a global `user:term_expansion/2` hook guarded by source and module
context. Its source marker initializes PITA, and EOF emits final support code.
SWI also supplies `prolog_load_context/2` and a defined expansion pipeline.

Ciao separates runtime imports from compiler extensions. Packages select
transformers; `load_compilation_module/1` loads their compiler code;
`add_sentence_trans/2` registers complete-source-item transformations. Its
three-argument transformers receive the target module. The XSB interface will
borrow explicit selection and context without implementing the full Ciao
framework.

References:

- [XSB PITA manual](userman/pita.tex)
- [XSB expansion documentation](userman/dcg.tex)
- [SWI term expansion](https://www.swi-prolog.org/pldoc/doc_for?object=term_expansion/2)
- [SWI expansion pipeline](https://www.swi-prolog.org/pldoc/doc_for?object=expand_term/2)
- [Ciao packages](https://ciao-lang.org/ciao/build/doc/ciao.html/packages.html)

## Implementation sequence

1. Capture the initial working-tree state. Use isolated Linux build and test
   trees so existing macOS artifacts and unrelated local edits are preserved.
2. Run the existing XSB regression suite and PITA's XSB-specific
   `test_pita_xsb/0` harness before changes. Record failures and warning counts.
3. Prototype PITA expansion through the existing hook. Verify the coin example
   and the legacy example suite, including fresh-process and cached loads.
4. Implement scoped provider selection and context, with independent tests for
   generated lists, ignored terms, fallback, includes, errors, and isolation.
5. Migrate direct PITA loading to the scoped interface and keep legacy
   translation available. Exercise probabilities and generated module behavior.
6. Rebuild the changed compiler/runtime Prolog modules, run focused tests, then
   rerun existing PITA and full XSB regressions. Compare failures with baseline.
7. Document the final API, usage, limitations, commands, and results in
   `term-expansion-pita-changes.md`.

## Acceptance checks

- An explicitly enabled `.pl` PITA source loads through normal consultation,
  returns the coin probability 0.51, and creates no intermediate `.P` source.
- Existing PITA translation and its enabled example regressions continue to run.
- Provider activation, state, and cleanup do not leak into another compilation.
- Legacy global hooks and standard DCGs retain their behavior.
- File completion and included-file completion are distinguished.
- Failure followed by another compilation works in the same XSB process.
- Fresh and cached loads are tested separately; stale bytecode cannot stand in
  for a successful first compilation.
- Existing regression differences are reported explicitly rather than hidden
  by updating expected output.

## Initial environment

The workspace contains macOS build artifacts and unrelated local changes.
The active sandbox is Linux/aarch64. A prior temporary Linux build exists, but
new validation will use a separate build/test tree and fresh logs. The test
instructions referenced by `XSB/AGENTS.md` as `xsbtests/AGENTS.md` are absent in
this checkout; the checked-in test scripts and repository instructions apply.

## Implementation status

Both milestones are implemented. The disposable global-hook prototype proved
direct coin loading before the compiler changes. A library import or
`use_term_expansion/1` selects an already loaded provider with a context-aware
three-argument callback. PITA shares its in-memory translator with its existing
file-producing path. The normal make path bootstraps the new expansion runtime
before recompiling its compiler clients.

Validation compares baseline and candidate full XSB runs, adds the independent
expansion contract to `basic_tests`, and compares all 51 enabled PITA query
answers through legacy, direct, and cached loading. See
[the implementation record](term-expansion-pita-changes.md) for commands,
results, and the remaining limitations.

The subsequent test-style revision keeps 12 permanent module/include fixtures,
generates eight failure cases temporarily, and reports each result and error
category through the normal `_old` comparison. The PITA comparison runner now
uses shell and Prolog with `gentest.sh`, reusing the existing PITA queries and
expected-result checks without a separate Python driver.

## Provider discovery through the target's imports

After `[pita]`, consulting the shipped `coin.pl` uses its existing
`:- use_module(library(pita)).` declaration. The target module is `coin` and
the provider of `term_expansion/3` is `pita`. Import discovery runs at the
parser's `expand_source_term/2` entry point. The steps and regression cases
below describe the implementation plan.
[Coin example](../packages/pita/examples/coin.pl) · [Source expansion](../syslib/term_exp.P)

1. Resolve the binding as the compiler reads the target's source. For a
   one-argument library import, check whether the named, loaded library
   exports `term_expansion/3`. For `use_module/2` and XSB's `import ... from`,
   select the provider when the import includes that hook. An import of
   `prob/2` alone is a runtime dependency. On a first compile, the target's
   new imports exist in the parser before they are visible to runtime
   predicate lookup. On recompilation, runtime lookup can see the previous
   version of the target. [Parser](../cmplib/parse.P)
2. Pass the resolved provider to `select_term_expansion/2` before reading
   the next source item. Share its initialization output, selection order,
   duplicate handling, includes, restart and cleanup with the explicit
   directive. Keep the package's existing EOF translation. Document the
   import forms and the direct consultation example in the expansion and
   PITA manuals. [Provider selection](../syslib/term_exp.P)

### PITA package regressions

- Copy each enabled example byte-for-byte into both disposable trees. Remove
  the directive prefix from `expansion_copy_input/3`, simplify the copy helpers
  to share one path, and use it for the focused copy of `coin.pl` too. Retain
  the legacy/direct distinction in `expansion_results/2`, where it chooses
  between `pita:load/1` and `consult/1`. [Prolog companion](../packages/pita/test_term_expansion.P)
- Keep the three XSB processes and the existing `run/1` query checks. Both
  direct runs must match all 51 structured legacy answers from the 19 enabled
  models at the existing tolerances. After fresh consultation, check that
  every model produced its expected `.xwam`. Verify those same objects were
  reused on the cached run, for example by comparing file identities before
  and after it. Matching answers alone would also pass after a silent rebuild.
  Retain the check for intermediate `.P` files. [Shell driver](../packages/pita/test_term_expansion.sh)
- Switch the generated `with_include.pl` and `broken.pl` to the PITA library
  import. Keep the included fragment bare. Expect `pita_translation_error`
  from the broken model, check cleanup, then load the included model in the
  same process and check probabilities 0.25 and zero. Preserve the coin
  checks for 0.51, 0.49 and 0.6. Generate one small model using only the
  explicit selector and its LPAD markers to cover existing PITA clients.
- Extend the existing `ordinary.P` fixture with a selective import of
  `prob/2`. Call it on the loaded coin model, verify `ordinary:plain(ok)`,
  and check that the compiler did not generate PITA state such as
  `ordinary:rule_n/1`. Also generate a tiny module with its own no-op
  `begin_lpad` and `end_lpad` directives and an ordinary fact inside the
  region. With PITA preloaded, that fact must retain its original arity. This
  catches accidental selection from a delimiter shared with MCINTYRE.
  Record named results for these controls and the explicit model. The two
  `matching_answers` reference counts stay at 51.
  [Package reference output](../packages/pita/test_term_expansion_old)

### Compiler regressions in basic_tests

| Case | Planned fixture and assertion |
| --- | --- |
| Discovery on a first compile | Change `scoped_b.P` to use only `use_module(library(second_provider))`. Its `source_fact(other)` must produce `scoped_b:second(other)`. This exercises a provider independent of PITA. |
| Mixed selection | Add the library import for `expansion_provider` ahead of the explicit selections in `scoped_a.P`. Check that it initializes and cleans up once for that session, handles the included clause, and wins when both providers match. Keep the legacy-hook and DCG fallback assertions. |
| Selective imports | In `initial.P`, import `term_expansion/3` from `initial_provider` using XSB syntax and require both facts emitted by initialization. Exercise `use_module(library(expansion_provider), [term_expansion/3])` in a generated `error_case/2` with `throw_me`. Require the exact `expansion_test_exception` and a cleared expansion context. |
| Recompile after removing an import | Write a temporary named module, compile and consult it with the hook import, then rewrite the same path without the import and with a fresh fact. Force `compile/1` and consult again in the same process. Verify expansion on the first pass, the ordinary fact on the second, and no new provider initialization on the second pass. Clean up the source and object with the existing helpers. |

Use the existing `report/2`, generated error cases and `_old` comparison.
Assert lifecycle counts in Prolog using session IDs, since `gentest.sh`
sorts the output. Keep the eight existing error cases and their expected
categories. These additions can reuse the 12 permanent fixtures.
[Core regression](../../xsbtests/basic_tests/term_expansion.P) ·
[Core reference output](../../xsbtests/basic_tests/term_expansion_old)

Run the core regression through `gentest.sh` and the package regression through
`XSB/packages/pita/test_term_expansion.sh /path/to/XSB/bin/xsb`. After
implementing discovery, rebuild XSB and compare the full regression suite
against the baseline under the same configuration.

The core and package tests from `97d3077` passed on the scoped compiler build.
In a disposable copy, deleting just the injected prefix made the fresh direct
run fail on the first coin model. A temporary hook that mapped a library's
exported expander to the existing selector then passed the native runner,
including both 51-answer comparisons and the focused include and error cases
switched to the library import.

The implemented resolver passed the core and PITA regressions on a sequential
Linux/aarch64 build bootstrapped from the distribution compiler objects. All
51 fresh and cached answers matched the legacy answers, and the cached run
reused each model's object. The full baseline and updated suites reported the
same three Janus differences. The suite passed with unconfigured Janus
excluded. The MiniZinc examples were skipped because its executable was absent.
