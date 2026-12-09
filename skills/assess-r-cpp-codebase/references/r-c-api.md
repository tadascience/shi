# R C API patterns

Reference for the `capi.*` and `r.*` ids of the inventory: code that
uses R's C API directly, alone or alongside Rcpp or cpp11. Checked
against R 4.5.3.

## `capi.include`

`Rinternals.h`, `Rdefines.h`, `Rembedded.h`, `Rinterface.h`,
`R_ext/*.h`.

- `Rinterface.h` and `Rembedded.h` indicate embedding.
- `Rdefines.h` is an old compatibility header, not recommended for
  new code.
- Since R 4.5.0, `R CMD INSTALL` compiles C++ with `-DR_NO_REMAP`:
  C++ code must use `Rf_`-prefixed names.

## `capi.registration`, `r.call`, `r.useDynLib`

`R_CallMethodDef` tables, `R_registerRoutines`, `R_useDynamicSymbols`,
`R_forceSymbols`, `R_RegisterCCallable`/`R_GetCCallable`, and on the R
side `.Call`, `.External`, `.C`, `.Fortran`, `useDynLib`.

- Check that every `.Call` target is registered with the right arity.
- `.C`, `.External` and `.Fortran` are outside shi's initial scope
  (#6): list them separately.
- `R_RegisterCCallable` is a cross-package C API: find its users.

shi: #6.

## `capi.protect`, `capi.static-sexp`

`PROTECT`/`UNPROTECT`, `PROTECT_WITH_INDEX`/`REPROTECT`,
`R_PreserveObject`/`R_ReleaseObject`, `static SEXP` variables.

- Check balance on every path, including early returns and error
  paths. `rchk` finds many imbalances statically.
- Objects stored in `static` variables must be preserved, and are
  usually never released.
- A C++ exception thrown between `PROTECT` and `UNPROTECT` skips the
  `UNPROTECT`. If the exception is caught and the routine returns
  normally, R warns about a stack imbalance. Only an R error resets the
  protection stack.

shi: #2, #12.

## `capi.error`

`Rf_error`, `Rf_errorcall`, `Rf_warning`, `R_CheckUserInterrupt`.

- In C++ code, each call is a potential non-local exit. If any C++
  object with a non-trivial destructor (`std::string`, `std::vector`,
  smart pointers, cpp11 or Rcpp handles) is alive in a calling frame,
  its destructor is skipped: a bug today.
- `Rf_warning` can also exit, when warnings are turned into errors.
- `R_CheckUserInterrupt` exits on interrupt.

shi: #1, #14.

## `capi.boundary`

`R_UnwindProtect`, `R_ContinueUnwind`, `R_ToplevelExec`,
`R_tryEval`, `R_tryEvalSilent`, `R_tryCatch`, `R_tryCatchError`,
`R_withCallingErrorHandler`, `R_ExecWithCleanup`.

- `R_ToplevelExec` and `R_tryEval` isolate evaluation: handler and
  restart stacks are cleared while they run, and the error condition is
  not returned.
- Record what each boundary is for: translating errors, cleanup,
  isolation or recovery.

shi: #1, #14.

## `capi.eval`

`Rf_eval`, `Rf_lang*`, `Rf_lcons`, `Rf_allocLang`, `Rf_findFun`,
`Rf_findVar`, `R_getVar`, `R_ParseVector`, `R_ParseEvalString`.

- Record the evaluation environment of each call.
- `R_ParseVector` can both return a failure status and exit non-locally.
- Calls built from objects that may be language objects or symbols
  evaluate them again.

shi: #4, #11.

## `capi.strings`

`CHAR`, `Rf_mkChar*`, `Rf_mkString`, `Rf_translateChar*`,
`Rf_getCharCE`, `Rf_reEnc`, `vmaxget`/`vmaxset`.

- `CHAR` returns the stored bytes, in the string's declared encoding.
- `Rf_mkChar` and `Rf_mkString` mark strings as native encoding. Use
  `Rf_mkCharCE(..., CE_UTF8)` for UTF-8.
- `Rf_translateChar*` may allocate transient memory, released by
  `vmaxset`.

shi: #5.

## `capi.extptr`

`R_MakeExternalPtr`, `R_ExternalPtrAddr`, `R_ClearExternalPtr`,
`R_RegisterCFinalizer(Ex)`.

- Record ownership, the finalizer, whether it runs at exit, and the
  thread on which the resource may be destroyed.
- A finalizer must not let a C++ exception escape.

shi: #9.

## `capi.int-length`

`LENGTH` and `Rf_length` return `int`. Code using them on vectors that
can be long (more than 2^31 - 1 elements) truncates. `XLENGTH` and
`Rf_xlength` return `R_xlen_t`.

shi: #3.

## `capi.altrep`

ALTREP classes and region access: `DATAPTR_RO`, `DATAPTR_OR_NULL`,
`*_GET_REGION`.

- `INTEGER()`, `REAL()` and friends materialise ALTREP vectors. Record
  where code avoids materialisation on purpose.
- Packages that define ALTREP classes need their own assessment: shi
  has no issue on implementing ALTREP classes yet.

shi: #3.

## `capi.rng`

`GetRNGstate`, `PutRNGstate`, `unif_rand`, `norm_rand`, `exp_rand`.

- Random draws must happen between `GetRNGstate()` and `PutRNGstate()`.
- An R error between the two skips `PutRNGstate()`.

shi: no issue covers RNG scope yet: a gap.

## `capi.embedding`

`Rf_initEmbeddedR`, `Rf_initialize_R`, `setup_Rmainloop`,
`run_Rmainloop`, `R_ReplDLL*`, `R_SetParams`, `ptr_R_*` console
callbacks, `R_Interactive`, `R_SignalHandlers`, `R_CStackLimit`,
`R_Visible`, `R_GlobalContext`, `Rf_endEmbeddedR`.

- Many of these are outside the API used by packages. List them, and
  how they are declared and linked on each platform (MSVC needs
  `__declspec(dllimport)` for data).
- Record the threading model: which thread initialises R and runs all
  R code.
- Record signal handling, C stack checking, and shutdown.

shi: #10, #11, #14.

## `capi.graphics`

`GEcreateDevDesc`, `GEaddDevice`, `DevDesc`, `R_GE_*`: graphics
devices implemented or observed by the code.

shi: #13.

## `capi.threads`

`std::thread`, `std::async`, `pthread_create`, OpenMP, TBB.

- Any R API call from a thread other than R's is a bug, including
  allocation, `PROTECT`, preservation, and `R_CheckUserInterrupt`.
- Check what crosses thread boundaries: R objects, pointers into R
  memory, or owned C++ copies.

shi: #2, #10.

## `r.sourceCpp`, `r.loadModule`

R code that compiles C++ at run time (`Rcpp::sourceCpp`,
`cpp11::cpp_source`, `cppFunction`) or loads Rcpp modules. Common in
tests, vignettes and examples. These need migrating too.

## Non-API entry points

The inventory lists names found in `tools:::nonAPI`. `R CMD check`
reports them, and R 4.5.0 upgraded several of these reports to
warnings. For each confirmed use:

- Note the replacement API when one exists, as described in Writing R
  Extensions, "Moving into C API compliance".
- Where none exists, the code depends on R internals: record why it is
  needed. For embedding hosts, this is expected and belongs in a single
  documented layer (shi #10).
