#include <tada/shi/all>

namespace exports
{

int twice(int value) { return 2 * value; }

} // namespace exports

// Only the configured namespace is registered.
namespace api
{

int ignored(int value) { return value; }

} // namespace api
