#include <tada/shi/sexp>

namespace api
{

SEXP identity(const SEXP declaration_name);
SEXP identity(SEXP value) { return value; }

#if SHI_TEST_EXPORT
SEXP configured(SEXP value) { return value; }
#else
SEXP unavailable(SEXP value) { return value; }
#endif

} // namespace api
