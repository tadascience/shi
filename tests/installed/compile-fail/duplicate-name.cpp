// expect: nonempty, unique and contain no NUL
#include <tada/shi/registration>
void f() {}
void g() {}
void init(DllInfo* dll)
{
    tada::shi::register_routines(dll, tada::shi::dot_call<"f", &f>, tada::shi::dot_call<"f", &g>);
}
