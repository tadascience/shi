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
