#include <tada/shi/registration>
#include <R_ext/Visibility.h>

namespace
{

tada::shi::sexp identity_sexp(tada::shi::sexp value) noexcept { return value; }

} // namespace

extern "C" attribute_visible void R_init_shioptions(DllInfo* dll)
{
    using tada::shi::call;
    tada::shi::register_routines(dll, {.force_symbols = false},
                                 call<"identity_sexp", &identity_sexp>);
}
