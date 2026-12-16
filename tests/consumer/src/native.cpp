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

void lock(SEXP environment)
{
    tada::shi::lock_r_functions("shiconsumer", CHAR(STRING_ELT(environment, 0)));
}

} // namespace

extern "C" attribute_visible void R_init_shiconsumer(DllInfo* dll)
{
    using tada::shi::dot_call;
    tada::shi::register_routines(dll,
        dot_call<"identity_sexp", &identity_sexp>,
        dot_call<"first", &first>,
        dot_call<"nothing", &nothing>,
        dot_call<"fail", &fail>,
        dot_call<"fail_with_length", &fail_with_length>,
        dot_call<"lock", &lock>);
    tada::shi::lock_r_functions("shiconsumer", "api");
}
