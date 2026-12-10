// expect: \.Call accepts at most 65 arguments
#include <tada/shi/registration>
#define SHI_X8 SEXP, SEXP, SEXP, SEXP, SEXP, SEXP, SEXP, SEXP
// 66 arguments.
void f(SHI_X8, SHI_X8, SHI_X8, SHI_X8, SHI_X8, SHI_X8, SHI_X8, SHI_X8, SEXP, SEXP) {}
void init(DllInfo* dll) { tada::shi::register_routines(dll, tada::shi::dot_call<"f", &f>); }
