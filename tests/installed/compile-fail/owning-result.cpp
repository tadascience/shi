// expect: Registered results must be void
#include <vector>
#include <tada/shi/registration>
std::vector<double> f() { return {}; }
void init(DllInfo* dll) { tada::shi::register_routines(dll, tada::shi::dot_call<"f", &f>); }
