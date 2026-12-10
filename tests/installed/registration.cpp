// Registration signatures that must compile: the counterparts of the
// rejected ones in compile-fail/.
#include <tada/shi/registration>

namespace shi = tada::shi;

namespace
{
void nothing() {}
SEXP raw(SEXP x) { return x; }
shi::sexp borrowed(shi::sexp x) noexcept { return x; }
int mixed(SEXP, shi::sexp, double, int, bool, shi::doubles_view) { return 0; }
shi::sexp variadic(shi::external_args args) { return *args.begin(); }
} // namespace

void register_all(DllInfo* dll)
{
    shi::register_routines(dll,
        shi::dot_call<"nothing", &nothing>,
        shi::dot_call<"raw", &raw>,
        shi::dot_call<"borrowed", &borrowed>,
        shi::dot_call<"mixed", &mixed>,
        shi::dot_external<"variadic", &variadic>);
}

void register_with_options(DllInfo* dll)
{
    shi::register_routines(dll, shi::registration_options{.force_symbols = false},
        shi::dot_call<"nothing", &nothing>);
}
