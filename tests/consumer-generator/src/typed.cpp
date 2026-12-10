#include <cstdint>
#include <numeric>

#include <tada/shi/all>

using namespace tada::shi;

namespace api
{

numeric total(doubles_view values)
{
    return std::accumulate(values.begin(), values.end(), numeric{0.0});
}

integer integer_sum(integers_view values)
{
    return std::accumulate(values.begin(), values.end(), integer{0});
}

logical either(logical left, logical right) { return left | right; }

// A typedef keeps its name in the generated declaration.
std::int32_t twice(std::int32_t value) { return 2 * value; }

} // namespace api
