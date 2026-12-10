# shi
C++ interoperability with R

## Public header convention

Public headers are extensionless and live under `tada/shi/`, mirroring
the `tada::shi` namespace. The core umbrella header is `<tada/shi/all>`.
Component headers such as `<tada/shi/sexp>`, `<tada/shi/vector>` and
`<tada/shi/registration>` can be included on their own.

```cpp
#include <tada/shi/vector>
#include <tada/shi/registration>
#include <tada/shi/all>
```

The original umbrella spelling, `<tada/shi>`, recalled Rcpp11's
`<Rcpp11>` header from 2014. It would require `shi` to be both a file
and a directory. Using `all` inside the directory keeps the extensionless
style and leaves room for granular headers without repeating the
`shi` prefix in every filename. Eigen provides a precedent for
extensionless public headers, and range-v3 uses an explicit `all`
umbrella. [Eigen header guide](https://libeigen.gitlab.io/eigen/docs-nightly/group__QuickRefPage.html)
· [range-v3 umbrella header](https://github.com/ericniebler/range-v3/blob/master/include/range/v3/all.hpp)

- Each public header must compile on its own. Component headers
  include their direct dependencies and must never include the
  umbrella. Preserve cpp11's granular dependency model while using
  C++20 capabilities to inform component boundaries.
- The umbrella exposes the core API. Optional behaviour, especially
  unwind protection, requires an explicit opt-in.
- Private implementation headers may use `.hpp` under `tada/shi/detail/`.
- The standalone C++ library and the `tada.shi` R package must expose
  identical public include paths. CMake configuration, installation,
  formatting and static analysis must handle extensionless headers.
  Cross-platform CI must check independent inclusion and installed
  include paths for both distributions.

## MVP

`tada::shi::sexp` is a borrowed handle. Wrapping or copying it leaves
garbage-collection protection with the caller. A value received as a
`.Call` argument is reachable for the duration of the call. Protect any
new R objects as needed before operations that allocate.

Register the DLL's complete set of `.Call` routines in its initializer.
The compiler derives arity from each function, and converts arguments
and results (see below). A `void` result maps to R's `NULL`.

```cpp
#include <tada/shi/all>
#include <R_ext/Visibility.h>

tada::shi::sexp identity(tada::shi::sexp x) { return x; }

extern "C" attribute_visible void R_init_example(DllInfo* dll)
{
    tada::shi::register_routines(dll,
        tada::shi::dot_call<"identity", &identity>);
}
```

With `useDynLib(example, .registration = TRUE, .fixes = "C_")` in
`NAMESPACE`, the R wrapper is `function(x) .Call(C_identity, x)`.
By default, registration disables dynamic lookup and requires symbol
objects. Pass `tada::shi::registration_options` first to change either,
for example `{.force_symbols = false}` to allow `.Call("identity", ...)`
when registering on `R_getEmbeddingDllInfo()`.

Use `tada::shi::dot_external<"name", &function>` in the same
`register_routines()` call to register a variadic `.External()` routine.
The C++ function takes one `tada::shi::external_args` by value and follows
the same result rules as `.Call()`. The argument view borrows the actual
arguments in order for the duration of the call. Dereferencing an iterator
yields a `sexp` value, and `tag()` gives the argument's name as an R symbol
or `R_NilValue` for an unnamed argument.
The trampoline translates C++ exceptions into R errors after C++
exception handling completes. The resulting condition is a plain
`simpleError`: this is provisional and may become a classed condition
(#6). It copies `std::exception::what()` into a buffer of 8,192 bytes,
as cpp11 does, and R truncates the message to
`getOption("warning.length")` (1,000 bytes by default, 8,170 at most).
R non-local exits require an explicit execution boundary wherever they
could skip C++ destruction.

### Vectors and values

`vector_view<T>` is a borrowed, read-only view of an R atomic vector. It
is a C++20 random-access, sized, borrowed view, so standard algorithms and
range adaptors apply directly.

| View | Element | NA |
| --- | --- | --- |
| `doubles_view` | `numeric` | `is_na()`, distinct from `is_nan()` |
| `integers_view` | `integer` | `is_na()` |
| `logicals_view` | `logical` | `is_na()` |
| `raws_view` | `std::byte` | none |
| `vector_view<double>` | `double` | `NA_REAL`, inside the value range |
| `vector_view<int>` | `int` | `NA_INTEGER`, inside the value range |

The short names view R values, with NA as a state of each element.
`vector_view<double>` and `vector_view<int>` view plain values instead,
for code that handles NA itself.

`logical`, `integer` and `numeric` follow R's NA semantics:

- Three-valued logic for `logical`. NA propagates through arithmetic, and
  integer overflow gives NA.
- Comparisons (`<`, `<=`, `>`, `>=`, `==`, `!=`) return a `logical`, NA
  when either side is NA (or NaN, for `numeric`). A `logical` does not
  convert to `bool`, so code that branches on a comparison decides what NA
  means, for example with `(x > 0).is_true()`. For the same reason, the
  types do not model `std::totally_ordered`.
- `identical(x, y)` tests identity, as R's `identical()`: NA is identical
  to NA, but not to NaN.
- `is_na()` tests for NA, and `value_or()` substitutes a value for it.
  `static_cast<int>` and `static_cast<double>` give the value R stores,
  with NA as `NA_INTEGER` or `NA_REAL`. There is no division of `integer`
  values: convert to `double` or `numeric` first, as R's `/` does.

Views never materialize ALTREP vectors. They use R's data pointer when it
exists, and otherwise read the vector region by region
(`*_GET_REGION`), which calls into R and may signal an R error. Because
the storage may not be contiguous, views do not model
`std::ranges::contiguous_range`; `span()` returns contiguous storage only
when R already has it.

Registered routines take views and scalars as arguments, and return
scalars or ranges, including lazy ones:

```cpp
using namespace tada::shi;

numeric total(doubles_view x) { return std::accumulate(x.begin(), x.end(), numeric{0.0}); }

auto scaled(doubles_view x, double k)
{
    return x | std::views::transform([k](numeric v) { return v * k; });
}
```

- `double` and `numeric` accept a length-one double or integer (`42L`
  becomes `42`). `int` and `integer` accept a length-one integer or a
  whole double within range. NA stays NA. `logical` accepts a length-one
  logical; `bool` also, but rejects NA.
- A forward range of `double`, `int`, `numeric`, `integer`, `logical`,
  `bool` or `std::byte` becomes a new R vector. Arguments stay reachable
  until the routine returns, so lazy views over them are safe to return.
- Specialize `tada::shi::from_r` and `tada::shi::to_r` for other types.
- Argument and result types must be trivially destructible, because an R
  error during conversion would skip their destructors. Owning
  containers such as `std::vector` are therefore rejected until explicit
  unwind protection exists (#1).

CMake installs the headers and the `tada::shi` interface target, with a
package version file: `find_package(shi 0.1 CONFIG REQUIRED)` accepts
any 0.1.x release. The CMake version is the version of tada.shi.
Standalone consumers supply the R include directory and link to R as
needed. The [tada.shi](https://github.com/tadascience/tada.shi) package
distributes the same headers to R packages via `LinkingTo`; it syncs
them from a recorded shi commit.

`pixi run validate` runs `Rscript --vanilla tools/validate.R` in a
locked environment with R, compilers and CMake from conda-forge (see
[pixi](https://pixi.sh)). The script also runs with your own toolchain.
It checks the CMake installation,
checks out tada.shi with the current headers, runs `R CMD check` on it
and runs the downstream R integration tests. It uses the tada.shi branch
with the same name as the current shi branch when one exists, for joint
work, and `main` otherwise. Set `TADA_SHI_SOURCE` to a local tada.shi
checkout, or `TADA_SHI_REF` to one of its branches, to override.

## Generate registration from an R package build

The experimental `shi generate-r-bindings` command requires Python 3.9 or later
and R configured to use Clang as its C++20 compiler. Install the command
with CMake:

```sh
cmake -S . -B build -DSHI_INSTALL_TOOLS=ON
cmake --install build --prefix "$HOME/.local"
```

With the installation's `bin` on your `PATH`, run `shi generate-r-bindings` from
the root of the R package. You can also pass a package directory.
The package should use `LinkingTo: tada.shi`, `CXX_STD = CXX20` in
`src/Makevars`, and `useDynLib(<package>, .registration = TRUE,
.fixes = "C_")` in `NAMESPACE`.

The command builds a temporary copy with `R CMD INSTALL` and captures
Clang's compile commands. It reads the AST for function definitions
directly in the global `api` namespace, using the active preprocessor
configuration and the parameter names from each definition. To register
another global namespace, name it in `DESCRIPTION`, for example
`Config/tada.shi/namespace: exports`. The R functions then live in an
environment of the same name: `exports::f` in C++ is `exports$f()` in R.

The environment and its bindings are locked, so its R functions cannot
be replaced. Installation does not keep the locks of bindings, so the
generated `R_init_<package>()` locks them again on every load with
`tada::shi::lock_r_functions("<package>", "api")`. Hand-written
registration can call it too, for an environment of R functions defined
in the package's R code. The
prototype targets regular C++ functions with signatures expressible
using types in the public shi and R headers.

A function with a single `tada::shi::external_args` parameter is registered
with `dot_external`. Its R wrapper is `function(...) .External(C_name, ...)`.

The first build disregards existing generated C++ and R files. The
command then builds and loads the package with fresh files before
writing `src/shi-routines.cpp` and `R/shi-routines.R` back to the
project. Commit those files so ordinary package builds can use them
directly.

A maintainer environment that puts `shi` on its path can expose it as
`pixi run bindings` by adding the following task to its pixi manifest:

```toml
[tasks]
bindings = "shi generate-r-bindings"
```

Run `Rscript --vanilla tools/validate.R --generator` with a Clang
toolchain to include the installed command in shi's downstream checks.
