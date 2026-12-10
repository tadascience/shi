#include <stdexcept>
#include <string>

#include <tada/shi/registration>
#include <R_ext/Visibility.h>

namespace
{

tada::shi::sexp identity_sexp(tada::shi::sexp value) noexcept { return value; }

SEXP first(SEXP value, tada::shi::sexp) { return value; }

void nothing() {}

void fail() { throw std::runtime_error("test C++ exception"); }

void fail_with_length(SEXP length)
{
    throw std::runtime_error(std::string(static_cast<std::size_t>(Rf_asInteger(length)), 'x'));
}

} // namespace

extern "C" attribute_visible void R_init_shiconsumer(DllInfo* dll)
{
    using tada::shi::call;
    tada::shi::register_routines(dll, call<"identity_sexp", &identity_sexp>,
                                call<"first", &first>, call<"nothing", &nothing>,
                                call<"fail", &fail>,
                                call<"fail_with_length", &fail_with_length>);
}
