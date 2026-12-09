---
name: assess-r-cpp-codebase
description: Assess an R package or a C++ application embedding R that uses Rcpp, cpp11 or the plain R C API, before migrating it to shi. Produces a report of the interoperability patterns found, their hazards, existing bugs, and the shi design areas they depend on. Use when asked to evaluate, audit or plan a migration of R/C++ code, or to find what shi needs to support a given code base.
---

# Assess an R/C++ code base

Produce an assessment report for a code base that uses Rcpp, cpp11 or
the plain R C API (`SEXP`), as the first step of a migration to shi.

shi has no implemented API yet. This skill therefore does not migrate
anything and does not recommend shi APIs. It establishes what the code
does at the R/C++ boundary, what a mechanical translation would get
wrong, and which shi design areas (GitHub issues) the code depends on.

## Rules

- **Read-only.** Do not modify the code base being assessed. Build and
  run its tests only if asked, and in a separate copy or worktree.
- **Evidence.** Every finding cites `file:line`. Distinguish what was
  confirmed by reading the code (or running it) from what a pattern
  match only suggests.
- **No invented API.** Refer to shi design areas by issue number, not
  to shi functions or types that do not exist.
- **Existing bugs are findings too.** Code that is already wrong (for
  example an R error jumping over C++ destructors) is reported
  separately from migration hazards, because it should be fixed
  whatever happens next.

## Steps

### 1. Inventory

Run the inventory script from the root of the code base:

```sh
sh skills/assess-r-cpp-codebase/scripts/inventory.sh <root>
sh skills/assess-r-cpp-codebase/scripts/inventory.sh -a <root>   # every location
```

It reports the project's facts (DESCRIPTION, Makevars, build files),
generated files, the dialects in use, counts and locations of
interoperability patterns, and candidate non-API entry points (from
R's own `tools:::nonAPI` list when `Rscript` is available).

The patterns are search heuristics. Treat them as a reading list.

### 2. Characterise the project

From the inventory and the build files, record:

- Kind: R package, application embedding R, or both. Embedding shows
  as `capi.embedding` matches (`Rf_initEmbeddedR`, console callbacks)
  or RInside (`rcpp.rinside`).
- Dialects: Rcpp, cpp11, plain C API, often mixed. Note Rcpp
  extensions (RcppArmadillo, RcppEigen, RcppParallel), which bring
  their own conversions and threading.
- Minimum R version (`Depends: R (>= ...)`) and C++ standard
  (`CXX_STD`, `SystemRequirements`). shi requires C++20.
- Build system (Makevars, configure, CMake) and platforms, including
  Windows and WebAssembly if relevant.
- Size: number of registered routines, files and lines involved.

### 3. Read each pattern

For each pattern id in the inventory, read the matching section of the
references, then read enough of the code to classify each occurrence:

- `references/rcpp.md` for `rcpp.*` ids.
- `references/cpp11.md` for `cpp11.*` ids.
- `references/r-c-api.md` for `capi.*` and `r.*` ids.

Classify each finding as one of:

| Class | Meaning |
| --- | --- |
| Mechanical | Direct translation, no semantic difference expected |
| Hazard | A mechanical translation would change behaviour |
| Bug | Already wrong today, independently of any migration |
| Gap | No shi design area covers it yet |

Prioritise reading where the references say a hazard or bug is likely:
argument mutation, RNG, errors and interrupts, external pointers,
global R objects, threads, strings and encodings.

### 4. Check cross-cutting concerns

Whatever the dialect:

- **Execution boundaries.** Which routines can raise R errors, and is
  every C++ object with a non-trivial destructor protected from the
  resulting non-local exit?
- **Ownership.** Global or `static` R objects, objects held across
  calls, preservation and release, destruction at unload or shutdown.
- **Threads.** Any R API use, or Rcpp/cpp11 object, reachable from a
  thread other than R's.
- **Non-API entry points.** Confirm the candidates with
  `R CMD check`, which reports them as NOTEs or WARNINGs.
- **Strings.** Encoding assumptions when converting to and from
  `std::string`, and `NA` handling.
- **Tests.** What the test suite exercises at the R/C++ boundary: errors,
  interrupts, garbage collection (`gctorture`), large or ALTREP inputs.

### 5. Map to shi

Map each hazard, bug and gap to the shi issue of its design area (see
the table in `AGENTS.md`). Read the issue before mapping: the issues
record requirements in detail, and the code may already be covered.

A gap, or a requirement the matching issue does not record yet, is
input for shi. List it in the report with the evidence. Posting it on
the issue is a separate step, with the maintainers' agreement.

### 6. Write the report

Use this structure:

```markdown
# Assessment: <project> (<version or commit>)

## Summary
Kind, dialects, size, and the three to five findings that matter most.

## Project
Build, R version, C++ standard, platforms, dependencies.

## Inventory
Pattern counts (from the script), with notes on false positives.

## Findings
### Bugs
### Hazards
### Gaps
Each: location, what happens, evidence (confirmed or suspected), shi issue.

## Dependencies on shi
Per shi issue: what this code base needs from that design area.

## Migration order
Which parts could move first once the corresponding shi areas exist,
and which are blocked. No shi API names.

## Not assessed
What was not read, built or run.
```
