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
- Provider selection must be explicit. Loading PITA must not transform
  unrelated programs.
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
direct coin loading before the compiler changes. The final implementation uses
`use_term_expansion/1` with an already loaded provider and a context-aware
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
