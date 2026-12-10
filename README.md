# shi
C++ interoperability with R

## Public header convention

Public headers are extensionless and live under `tada/shi/`, mirroring
the `tada::shi` namespace. The core umbrella header is `<tada/shi/all>`.
The following paths illustrate the convention. Component names and API
boundaries remain open.

```cpp
#include <tada/shi/doubles>
#include <tada/shi/integers>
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
The compiler derives arity from each function. Parameters are passed by
value as `SEXP` or `tada::shi::sexp`. A `void` result maps to R's `NULL`.

```cpp
#include <tada/shi/all>
#include <R_ext/Visibility.h>

tada::shi::sexp identity(tada::shi::sexp x) { return x; }

extern "C" attribute_visible void R_init_example(DllInfo* dll)
{
    tada::shi::register_routines(dll, tada::shi::call<"identity", &identity>);
}
```

With `useDynLib(example, .registration = TRUE, .fixes = "C_")` in
`NAMESPACE`, the R wrapper is `function(x) .Call(C_identity, x)`.
By default, registration disables dynamic lookup and requires symbol
objects. Pass `tada::shi::registration_options` first to change either,
for example `{.force_symbols = false}` to allow `.Call("identity", ...)`
when registering on `R_getEmbeddingDllInfo()`.

In an R package, `tada.shi::register_routines()` can write this code:
it registers the functions declared directly in a namespace, `api` by
default, with no annotation, and generates their R functions. It finds
the functions by scanning the sources; the compiler still checks every
signature through `call`.

The trampoline translates C++ exceptions into R errors after C++
exception handling completes. The resulting condition is a plain
`simpleError`: this is provisional and may become a classed condition
(#6). It copies `std::exception::what()` into a buffer of 8,192 bytes,
as cpp11 does, and R truncates the message to
`getOption("warning.length")` (1,000 bytes by default, 8,170 at most).
R non-local exits require an explicit execution boundary wherever they
could skip C++ destruction.

CMake installs the headers and the `tada::shi` interface target.
Standalone consumers supply the R include directory and link to R as
needed. The [tada.shi](https://github.com/tadascience/tada.shi) package
distributes the same headers to R packages via `LinkingTo`; it syncs
them from a recorded shi commit.

`Rscript --vanilla tools/validate.R` checks the CMake installation,
checks out tada.shi with the current headers, runs `R CMD check` on it
and runs the downstream R integration tests. It uses the tada.shi branch
with the same name as the current shi branch when one exists, for joint
work, and `main` otherwise. Set `TADA_SHI_SOURCE` to a local tada.shi
checkout, or `TADA_SHI_REF` to one of its branches, to override.
