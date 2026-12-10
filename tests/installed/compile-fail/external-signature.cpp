// expect: \.External functions must take one tada::shi::external_args
#include <tada/shi/registration>
void f(SEXP) {}
void init(DllInfo* dll) { tada::shi::register_routines(dll, tada::shi::dot_external<"f", &f>); }
