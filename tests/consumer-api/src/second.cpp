#include <tada/shi/sexp>

// The generated declarations need this alias too.
namespace shi = tada::shi;

namespace api
{

void nothing() {}

shi::sexp second(SEXP ignored, shi::sexp value) { return value; }

} // namespace api
