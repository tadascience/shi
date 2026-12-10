#include <tada/shi/sexp>

namespace shi = tada::shi;

namespace api
{

shi::sexp second(SEXP ignored, shi::sexp value) noexcept { return value; }

} // namespace api
