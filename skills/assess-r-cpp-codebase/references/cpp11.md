# cpp11 patterns

Reference for the `cpp11.*` ids of the inventory. Behaviour described
here was checked against cpp11 0.5.5.9000 sources. Check again against
the version the code base uses (vendored headers are common) when it
matters.

## `cpp11.include`

cpp11 headers. Check whether the package uses the installed cpp11
(`LinkingTo: cpp11`) or vendors the headers (`cpp11::cpp_vendor()`,
headers under `inst/include/` or `src/`). A vendored copy fixes the
cpp11 version.

## `cpp11.register`

`[[cpp11::register]]` functions, wrapped by `cpp11::cpp_register()`
into `src/cpp11.cpp` and `R/cpp11.R`. `[[cpp11::init]]` functions run
at load time.

The generated wrapper converts arguments with `cpp11::as_cpp`, calls
the function inside `BEGIN_CPP11`/`END_CPP11` and converts the result
with `cpp11::as_sexp`. It opens **no** RNG scope.

Look for:

- Functions that draw random numbers (`capi.rng`) without their own
  `GetRNGstate()`/`PutRNGstate()`: a bug today.
- `[[cpp11::init]]` functions and what they register.

shi: #6.

## `cpp11.writable`

`cpp11::writable::` vectors and lists.

- Read-only types (`cpp11::doubles`) borrow the R object. Writable types
  copy it when constructed from a `SEXP` or another vector
  (`Rf_shallow_duplicate`), so writes never reach the caller's object.
  This is the opposite of Rcpp.
- Initializer-list construction exists only for writable types, so code
  often builds a writable vector to return a read-only value.
- `push_back` grows the vector with spare capacity. The final length is
  set when the vector converts to `SEXP`.

shi: #3 (construction and mutability), #7 (lists).

## `cpp11.sexp`

`cpp11::sexp` handles: preserved through cpp11's preservation store.

- There is a move constructor but no move assignment:
  `x = std::move(y)` copies (releases, then acquires a new token).
- Copy assignment releases the old token before acquiring the new one.
- The store is per package (a `static` in an inline function).

Look for handles stored in global or `static` variables: their
destructors run at library unload or process exit, possibly after R
has shut down.

shi: #2, #12.

## `cpp11.safe`

`cpp11::safe[fn](args)`, `safe.noreturn`, `cpp11::unwind_protect`.

- Each use converts an R error in one R API call into a C++ exception.
  Element access and most conversions are **not** protected.
- Classify each use by the boundary it needs: an R API call that can
  error, an evaluation, or a cleanup.
- `unwind_protect` keeps one continuation token per template
  instantiation. Protected calls from destructors that run while an R
  error is unwinding may share it (see shi #1).

shi: #1.

## `cpp11.boundary`

`BEGIN_CPP11`/`END_CPP11` written by hand, and `unwind_exception`.

- `END_CPP11` turns a C++ exception into an R error from its message,
  truncated to 8192 bytes. The exception type is lost, and the
  condition is a plain error without a call.
- R code or tests that match error messages depend on this format.

shi: #1, #6.

## `cpp11.function`

`cpp11::function`, `cpp11::package("pkg")["fn"]`.

- Calls are evaluated in the global environment.
- Arguments are inserted into the call after conversion. A language
  object or a symbol passed as an argument is evaluated again instead
  of being passed as data. Look for arguments that can be calls,
  formulas' parts, symbols or quosures.
- `package("pkg")` finds a namespace that is already loaded, or errors.

shi: #4.

## `cpp11.named-arg`

`"name"_nm = value`, `cpp11::named_arg`.

- The value is converted to an R object when assigned, not when used.

shi: #8, #7.

## `cpp11.external-pointer`

`cpp11::external_pointer<T>`.

- The move assignment and `nullptr` assignment operators return no
  value (undefined behaviour) and are `noexcept` while allocating. Any
  use of them is a bug today.
- Move construction creates a new R external pointer.
- Copy shallow-duplicates the R object, sharing the native pointer.
- `reset()` deletes the previous pointee, even if other handles refer
  to it.

shi: #9.

## `cpp11.strings`

`cpp11::r_string`, `as_cpp<std::string>`, `as_sexp`.

- Conversion to `std::string` translates to UTF-8
  (`Rf_translateCharUTF8`). Conversion to R marks strings as UTF-8.
- Check `NA_STRING` handling and scalar versus first-element semantics.

shi: #5.

## `cpp11.store-internals`

`cpp11::detail::store`, `store::count()`: internal API, typically used
by tests to check preservation balance.

- These tests express an ownership invariant worth keeping. Record what
  they assert.

shi: #12.
