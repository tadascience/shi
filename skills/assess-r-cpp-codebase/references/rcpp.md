# Rcpp patterns

Reference for the `rcpp.*` ids of the inventory. Behaviour described
here was checked against Rcpp 1.1.2.9 sources. Check again against the
version the code base uses when it matters.

Each entry: what the pattern is, what to look for when reading the
code, and the shi design area.

## `rcpp.include`, `rcpp.plugins-depends`

Rcpp headers and attributes such as `// [[Rcpp::plugins(cpp11)]]` or
`// [[Rcpp::depends(RcppArmadillo)]]`.

- Record which Rcpp extensions are used. RcppArmadillo and RcppEigen
  bring `as`/`wrap` conversions for their types. RcppParallel brings
  threads (see `rcpp.parallel`).
- Plugins state the C++ standard the code expects.

## `rcpp.export`, `rcpp.export-rng-false`

`// [[Rcpp::export]]` functions, wrapped by `compileAttributes()` into
`src/RcppExports.cpp` and `R/RcppExports.R`.

The generated wrapper:

- converts each argument with `Rcpp::traits::input_parameter<T>`;
- opens an `Rcpp::RNGScope` (`GetRNGstate()`/`PutRNGstate()`) unless the
  attribute says `rng = false`;
- converts the result with `Rcpp::wrap`;
- translates exceptions in `BEGIN_RCPP`/`END_RCPP` (see `rcpp.errors`).

Look for:

- Options: `name =`, `rng = false`, `invisible = true`, `signature =`.
- Whether the R wrappers are part of the package's API or internal.
- Hazard: the RNG scope is implicit. A migration that drops it changes
  random number streams or leaves R's RNG state unsaved (see
  `rcpp.rng`).

shi: #6 (registration and typed bindings).

## `rcpp.interfaces`

`// [[Rcpp::interfaces(r, cpp)]]` generates headers in `inst/include/`
that let other packages call the exported functions through
`R_GetCCallable`.

- This is a cross-package C++ API: other packages may depend on it.
  Find the reverse dependencies before planning any change.

shi: #6. Cross-package callable interfaces are not covered by any shi
issue yet: a gap.

## `rcpp.module`

`RCPP_MODULE`, `class_<T>`, `.constructor`, `.method`, `.field`,
loaded in R with `loadModule()` (`r.loadModule`).

Modules expose C++ classes to R as reference class objects backed by
external pointers, with method dispatch done by Rcpp at run time.

- Inventory every exposed class, method and field, and the R code that
  uses them.
- This is usually the largest migration item.

shi: #9 (external pointers) for the object handle, #6 for routines. No
shi issue covers exposing C++ classes to R yet: a gap.

## `rcpp.rng`

`RNGScope`, `R::rnorm` and friends, `Rcpp::runif`, `unif_rand`.

- Any random number generation relies on the RNG scope opened by the
  generated wrapper. Check functions exported with `rng = false` that
  still draw random numbers: that is a bug today.
- cpp11 opens no RNG scope. A migration must make it explicit.

shi: no issue covers RNG scope yet: a gap.

## `rcpp.vector-types`

`NumericVector`, `IntegerMatrix`, `List`, `DataFrame` and the other
vector, matrix and list types.

Two semantic differences matter for any migration:

- **Copy shares the object.** Copy construction and assignment make a
  second handle to the same R object. Writing through one is visible
  through the other, and through the caller's R variable when the
  vector came from an argument. `clone()` makes a real copy.
- **Construction coerces.** `NumericVector x(s)` converts `s` with
  `r_cast`. An integer vector becomes a new double vector, silently.
  Other libraries reject the wrong type instead.

Look for:

- Functions that modify an argument in place. This mutates the
  caller's R object, which breaks R's value semantics, but callers may
  rely on it.
- Arguments of one R type passed where another is expected.
- Matrix row and column proxies, `Dimension`, `attr()`, `names()`.

shi: #2 (ownership), #3 (typed vectors), #7 (lists). Matrices are not
yet covered explicitly by #3: check and record if needed.

## `rcpp.clone`

Explicit deep copies. Each one marks a place where the author relied on
copy semantics: read the surrounding code with `rcpp.vector-types` in
mind.

shi: #2, #3.

## `rcpp.as-wrap`, `rcpp.as-wrap-specialization`

Conversions between R objects and C++ values, and user specialisations
of `Rcpp::as<T>` or `Rcpp::wrap`, usually declared after
`RcppCommon.h` and before `Rcpp.h`.

- Each specialisation is a conversion contract for a user type. List
  them with their types.
- `as<T>` on a scalar accepts a length-one vector and may coerce.

shi: conversion customisation is discussed in #4 and #6.

## `rcpp.named`

`List::create(_["a"] = x)`, `Named("a")`, `::create(...)`.

Named construction of lists and vectors.

shi: #7 (lists), #8 (named argument descriptors).

## `rcpp.function`

`Rcpp::Function`, `Rcpp::Environment`, `Environment::namespace_env`,
`Rcpp_eval`.

- `Function("name")` looks the function up from the global
  environment when the object is constructed. A user can mask it.
  Prefer noting where `namespace_env` is used instead.
- Calls are evaluated in the global environment and are unwind
  protected (`Rcpp_fast_eval`): an R error becomes a C++ exception.
- Arguments that are language objects or symbols are inserted into the
  call and evaluated again.

shi: #4 (expressions, calls, evaluation), #1 (boundaries).

## `rcpp.errors`

`Rcpp::stop`, `Rcpp::warning`, `Rcpp::exception`,
`Rcpp::checkUserInterrupt()`, `BEGIN_RCPP`/`END_RCPP`.

- `END_RCPP` turns C++ exceptions into R conditions whose classes
  include the C++ exception type, and turns
  `checkUserInterrupt()` interrupts back into R interrupts. R code may
  test those classes: search the R code and tests.
- `Rf_error` or `Rf_warning` called directly from code with C++ objects
  on the stack bypasses their destructors (and a warning can become an
  error with `options(warn = 2)`). Check for these with `capi.error`:
  they are bugs today.

shi: #1, #6, #14.

## `rcpp.xptr`

`Rcpp::XPtr<T>`, its finalizer template parameter, `checked_get()`,
`release()`.

- Record who owns the pointee, which thread may destroy it, and whether
  the R object is reachable from more than one handle.

shi: #9.

## `rcpp.sugar`

Vectorised expressions such as `ifelse`, `is_na`, `sapply`, `cumsum`.

- Sugar propagates `NA` with R's rules. A rewrite with standard
  algorithms must handle `NA` explicitly.
- Matches are approximate: sugar also uses operators (`x + y` on
  vectors) that the inventory cannot find.

shi: #3 (ranges and missing values).

## `rcpp.string`

`Rcpp::String`, `CharacterVector`, `StringVector`.

- `as<std::string>` returns the stored bytes (`CHAR()`) without
  translation to UTF-8. cpp11 translates. A migration can change the
  bytes seen by C++ for strings that are not UTF-8 or ASCII.
- Check `NA_STRING` handling: `"NA"` and `NA` must stay distinct.

shi: #5.

## `rcpp.nullable`

`Rcpp::Nullable<T>`: an argument that may be `NULL`.

shi: #6 (argument conversion).

## `rcpp.parallel`

RcppParallel (`RVector`, `RMatrix`), OpenMP, `std::thread`, TBB.

- Any R API call, allocation, or Rcpp object access from a worker
  thread is a bug. RcppParallel's `RVector` is designed for read and
  write access to existing memory only.
- Interrupt checks from worker threads are a bug.

shi: #2 and #10 (thread affinity).

## `rcpp.rinside`

RInside: `RInside R(argc, argv)`, `parseEval`, `parseEvalQ`, `R["x"]`.

- One instance per process. Creating a new one after destruction
  initialises R again, which R does not support.
- `parseEval` reports failures as a return code or a
  `std::runtime_error`. The R condition is lost.
- Incomplete input returns the success code without a result.
- Signal handlers are disabled and C stack checking is turned off.

shi: #10 (embedding), #11 (parsing), #14 (conditions).
