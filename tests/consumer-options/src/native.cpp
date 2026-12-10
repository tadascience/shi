#include <tada/shi/registration>
#include <R_ext/Visibility.h>

namespace
{

tada::shi::sexp identity_sexp(tada::shi::sexp value) noexcept { return value; }

tada::shi::sexp first_tag(tada::shi::external_args args)
{
    const auto first = args.begin();
    return first == args.end() ? tada::shi::sexp{R_NilValue} : first.tag();
}

} // namespace

extern "C" attribute_visible void R_init_shioptions(DllInfo* dll)
{
    tada::shi::register_routines(dll, {.force_symbols = false},
        tada::shi::dot_call<"identity_sexp", &identity_sexp>,
        tada::shi::dot_external<"first_tag", &first_tag>);
}
