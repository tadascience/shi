#include <cstdint>
#include <numeric>

#include <tada/shi/all>

using namespace tada::shi;

namespace api
{

double total(doubles_view values) { return std::accumulate(values.begin(), values.end(), 0.0); }

integer integer_sum(vector_view<integer> values)
{
    return std::accumulate(values.begin(), values.end(), integer{0});
}

logical either(logical left, logical right) { return left | right; }

// A typedef keeps its name in the generated declaration.
std::int32_t twice(std::int32_t value) { return 2 * value; }

} // namespace api
