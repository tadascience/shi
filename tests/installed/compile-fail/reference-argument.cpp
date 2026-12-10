// expect: Registered arguments must be taken by value
#include <tada/shi/registration>
void f(const tada::shi::doubles_view&) {}
void init(DllInfo* dll) { tada::shi::register_routines(dll, tada::shi::dot_call<"f", &f>); }
