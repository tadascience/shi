// expect: Registered arguments must be taken by value
#include <string>
#include <tada/shi/registration>
void f(std::string) {}
void init(DllInfo* dll) { tada::shi::register_routines(dll, tada::shi::dot_call<"f", &f>); }
