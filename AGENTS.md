# Agent instructions for shi

## Project overview

shi is a C++20 library for interoperability between R and C++.

It targets both directions:

- R packages that call C++ through native routines.
- Standalone C++ applications that embed R.

Embedding support is an optional component. Ordinary R package
development must not depend on it.

Both native and WebAssembly builds are targets.

The public API starts with a borrowed R object handle and native routine
registration. The GitHub issues record the broader design.

## Where knowledge lives

| Knowledge | Location |
| --- | --- |
| Requirements and design analysis | GitHub issues, one per design area |
| Build, conventions, invariants | This file |
| Migration guidance for existing code bases | `skills/` |

The issues are the single record of requirements. When new evidence
appears (an experiment, a downstream integration, a bug in prior
art), extend the matching issue rather than opening a new one. Open a
new issue only for a design area that none of them covers.

API syntax in the issues is exploratory, not an established
interface.

| Issue | Design area |
| --- | --- |
| #1 | Execution boundaries and unwind protection |
| #2 | Object ownership and lifetime |
| #3 | Typed vectors, ranges and contiguous access |
| #4 | Expressions, calls and evaluation |
| #5 | UTF-8 strings and encoding semantics |
| #6 | Native routine registration and typed bindings |
| #7 | Heterogeneous and named lists |
| #8 | Named argument descriptors and `_nm` |
| #9 | External pointers and finalization |
| #10 | Embedding R in C++ applications |
| #11 | Parsing, diagnostics and source references |
| #12 | Ownership diagnostics and lifetime testing |
| #13 | Graphics devices |
| #14 | Condition observation and handling |
| #50 | Environments, bindings and promises |

Read the issues of the area you work on, including their comments,
before proposing or changing a design.

## Design principles

These recur across the issues. A change that departs from them needs
an explicit design discussion.

- **Independent concerns.** Ownership, execution boundaries,
  construction, evaluation, encoding and validation are separate
  dimensions. Do not couple them in one abstraction.
- **Explicit unwind protection.** Protection from R non-local exits is
  a deliberate choice of the caller, never an implicit cost of every
  operation.
- **Execution boundaries are distinct.** Unwind protection, isolated
  top-level execution, context-preserving evaluation, cleanup and
  translation into C++ exceptions are different capabilities, not
  interchangeable implementations of "safe evaluation".
- **Borrowed versus owning.** Every handle, view and string states
  whether it owns or borrows, and what invalidates a borrowed view.
- **No R runtime for pure C++ descriptors.** Names, symbols, argument
  descriptors and deferred expressions are constructed without
  allocating R objects. Materialization and evaluation are separate,
  runtime steps.
- **Preserve R semantics.** Do not reject valid R constructs for the
  sake of compile-time validation. Do not replace R's evaluation,
  condition or warning machinery with an approximation.
- **Honest guarantees.** Do not advertise iterator, range, contiguity
  or `noexcept` guarantees the implementation cannot provide.
- **Limits of the type system.** Concepts can constrain interfaces.
  They cannot establish that a call chain is safe to cross with an R
  non-local exit, that a handler is semantically transparent, or that
  code runs on the R thread. Back such properties with runtime tests.
- **Pay for what you use.** Simple cases must not pay for elaborate
  ownership, finalization or diagnostics machinery.

## C++ conventions

- C++20 is the baseline. Do not use C++23 features without an
  explicit decision.
- The supported toolchains are not decided yet. Native and WebAssembly
  builds are targets, and embedding code paths need Windows/MSVC
  coverage (#10).
- Prefer concepts and `requires` clauses to SFINAE for constraints.
- Prefer RAII and explicit ownership over manual resource management.
- Use the `Rf_`-prefixed R API names. `R CMD INSTALL` compiles C++
  with `-DR_NO_REMAP` since R 4.5.0.
- Avoid unnecessary dependencies and unrelated refactoring.

## R API usage

- Use only the documented R C API in code that R packages compile.
  `R CMD check` reports non-API entry points, and R 4.5 upgraded
  several of these reports to warnings.
- Code that embeds R may need runtime data outside the API (for
  example `R_Visible`). Keep such declarations in one place, with the
  correct import linkage on each platform, and label them as non-API.
  Do not redeclare symbols that R's public headers already declare.

## R runtime safety

R is not thread-safe.

- All R API operations run on the thread that owns the R runtime:
  allocation, evaluation, preservation and release.
- Destructors that release R resources must run on that thread, and
  before the runtime shuts down.
- An object must stay reachable by the garbage collector for its whole
  required lifetime.

R errors, interrupts and restarts can perform non-local jumps that
bypass C++ destructors.

- Never let a C++ exception escape through R's C ABI: native routine
  entry points, finalizers and callbacks.
- Complete C++ exception handling before resuming an R unwind.
- Preserve the original R condition. Do not reconstruct an error from
  its message.

## Prior art

cpp11, Rcpp and RInside solve parts of the same problem.

- Study their behaviour, including their source, before designing the
  corresponding area of shi, and record relevant findings in the
  matching issue.
- Do not reimplement them without a concrete design motivation.
- Where shi and these libraries coexist in one code base, the
  interaction must be explicit (for example, objects passed between
  them and their preservation stores, see #2).

## Build and packaging

- Use CMake as the primary build system for the standalone C++ library.
  Keep targets, installation and downstream consumption checks in CMake.
- Pixi provides the reproducible contributor environment: R, the
  compilers R was built with, CMake and testthat from conda-forge,
  locked in `pixi.lock`. The build remains usable with CMake and an
  independently provisioned toolchain, and CI also validates with the
  toolchains CRAN uses (`r-lib/actions/setup-r`), which are those of
  tada.shi's users.
- The R distribution lives in
  [tada.shi](https://github.com/tadascience/tada.shi), which syncs the
  headers from a recorded shi commit. Follow its contributor guide for
  package changes. Do not keep package metadata in this repository.

## Validation

Run `pixi run validate` (or `Rscript --vanilla tools/validate.R` with
your own toolchain) to check the CMake installation, check tada.shi with
the current headers, and exercise installed downstream packages. See the README for the public header convention.

Expected coverage, described in the issues:

- Forced garbage collection and `gctorture`.
- Preservation balance after successful and failed operations.
- Repeated R errors, interrupts and recovery.
- Compile-time checks of concepts and diagnostics.
- Native and WebAssembly builds.

Report the validation actually performed, including failures, skipped
targets and unavailable environments. Do not claim that a target has
been validated when its tests have not run.

## Skills

`skills/` holds guidance for agents, and for people, migrating
existing code bases to shi:

- From Rcpp.
- From cpp11.
- From the plain R C API (`SEXP`, `PROTECT`/`UNPROTECT`,
  `R_CallMethodDef`).

Each skill lives in `skills/<name>/SKILL.md`, where `<name>` is
lowercase and hyphenated (for example `migrate-from-rcpp`). The
Markdown file's front matter gives its `name` and a `description` of
when to use it. Keep skills independent of any AI provider.

When a task matches a skill's description, read its `SKILL.md` before
starting.

- A skill only recommends shi APIs that exist. Until an area is
  implemented, its skill covers assessment: an inventory of the
  patterns found and their hazards, mapped to the matching issue.
- A migration is incremental, and each step is validated by tests.
- Record the semantic differences a mechanical translation would miss,
  for example copy semantics, implicit unwind protection, RNG scope
  (`GetRNGstate`/`PutRNGstate`) and the re-evaluation of language
  objects passed as call arguments (#4).
- A migration that reveals a missing capability is a requirement for
  shi: record it in the matching issue.
