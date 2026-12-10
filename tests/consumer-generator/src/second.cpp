#include <tada/shi/external_args>

namespace shi = tada::shi;

namespace api
{

shi::sexp second(SEXP ignored, shi::sexp value) noexcept { return value; }

shi::sexp sum_integers(shi::external_args args)
{
    double total = 0;
    for (shi::sexp value : args)
        total += Rf_asReal(value.get());
    return shi::sexp{Rf_ScalarReal(total)};
}

} // namespace api
