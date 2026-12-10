// Compile-time checks of the guarantees shi advertises.
#include <limits>
#include <ranges>
#include <string>
#include <type_traits>
#include <vector>

#include <tada/shi/all>

namespace shi = tada::shi;

template <typename View>
constexpr bool is_borrowed_random_access_view =
    std::ranges::random_access_range<View> && std::ranges::sized_range<View> &&
    std::ranges::view<View> && std::ranges::borrowed_range<View> &&
    std::is_trivially_destructible_v<View> &&
    std::is_trivially_destructible_v<std::ranges::iterator_t<View>>;

static_assert(is_borrowed_random_access_view<shi::doubles_view>);
static_assert(is_borrowed_random_access_view<shi::integers_view>);
static_assert(is_borrowed_random_access_view<shi::logicals_view>);
static_assert(is_borrowed_random_access_view<shi::raws_view>);

// ALTREP vectors may have no data pointer: no contiguity is advertised.
static_assert(!std::ranges::contiguous_range<shi::doubles_view>);

// The short names are views of R values, NA-aware.
static_assert(std::same_as<std::ranges::range_value_t<shi::doubles_view>, shi::numeric>);
static_assert(std::same_as<std::ranges::range_value_t<shi::integers_view>, shi::integer>);
static_assert(std::same_as<std::ranges::range_value_t<shi::logicals_view>, shi::logical>);
static_assert(is_borrowed_random_access_view<shi::vector_view<double>>);
static_assert(is_borrowed_random_access_view<shi::vector_view<int>>);
static_assert(std::same_as<std::ranges::range_value_t<shi::raws_view>, std::byte>);

// Three-valued logic.
static_assert((!shi::logical(true)).is_false());
static_assert((!shi::na_logical).is_na());
static_assert((shi::na_logical & false).is_false());
static_assert((shi::na_logical & true).is_na());
static_assert((shi::na_logical | true).is_true());
static_assert((shi::na_logical | false).is_na());
static_assert(shi::logical::from_r(2).is_true());
static_assert(!std::is_convertible_v<shi::logical, bool>);
static_assert((shi::logical(true) == true).is_true());
static_assert((shi::na_logical == true).is_na());
static_assert((shi::na_logical != shi::na_logical).is_na());
static_assert(identical(shi::na_logical, shi::na_logical));
static_assert(!identical(shi::na_logical, shi::logical(false)));

// NA-aware integer and numeric.
static_assert(identical(shi::integer(2) + 3, shi::integer(5)));
static_assert((shi::na_integer + 1).is_na());
static_assert((shi::integer(2147483647) + 1).is_na());
static_assert((shi::integer(-2147483647) - 1).is_na());
static_assert(shi::integer(-2147483647).value() == -2147483647);
static_assert(shi::na_integer.value_or(0) == 0);
static_assert(shi::na_numeric.is_na() && !shi::na_numeric.is_nan());
static_assert((shi::na_numeric + 1.0).is_na());
static_assert(shi::numeric(std::numeric_limits<double>::quiet_NaN()).is_nan());
static_assert(identical(shi::numeric(1.5) * 2.0, shi::numeric(3.0)));

// Comparisons follow R: they return a logical, NA when either side is NA.
static_assert(std::same_as<decltype(shi::integer(1) < shi::integer(2)), shi::logical>);
static_assert((shi::integer(1) < 2).is_true());
static_assert((shi::integer(2) <= 1).is_false());
static_assert((shi::integer(3) == 3).is_true());
static_assert((shi::na_integer > 0).is_na());
static_assert((shi::na_integer == shi::na_integer).is_na());
static_assert((shi::numeric(1.5) > 1.0).is_true());
static_assert((shi::numeric(1.0) != 1.0).is_false());
static_assert((shi::na_numeric < 1.0).is_na());
static_assert((shi::numeric(std::numeric_limits<double>::quiet_NaN()) >= 0.0).is_na());
// Without bool comparisons they are not std::totally_ordered: algorithms
// that order values need an explicit decision about NA.
static_assert(!std::totally_ordered<shi::integer> && !std::totally_ordered<shi::numeric>);
static_assert(!std::equality_comparable<shi::integer>);

// identical() is R's identity: NA is identical to NA, not to NaN; 0 is
// identical to -0.
static_assert(identical(shi::na_integer, shi::na_integer));
static_assert(identical(shi::na_numeric, shi::na_numeric));
static_assert(!identical(shi::na_numeric, shi::numeric(std::numeric_limits<double>::quiet_NaN())));
static_assert(identical(shi::numeric(0.0), shi::numeric(-0.0)));

// Explicit conversions to the values R stores.
static_assert(!std::is_convertible_v<shi::integer, int>);
static_assert(static_cast<int>(shi::integer(42)) == 42);
static_assert(static_cast<int>(shi::na_integer) == std::numeric_limits<int>::min());
static_assert(static_cast<double>(shi::integer(42)) == 42.0);
static_assert(shi::numeric(static_cast<double>(shi::na_integer)).is_na());
static_assert(static_cast<double>(shi::numeric(2.5)) == 2.5);

// Conversions.
static_assert(shi::from_r_convertible<double> && shi::from_r_convertible<int> &&
              shi::from_r_convertible<bool> && shi::from_r_convertible<shi::logical>);
static_assert(!shi::from_r_convertible<std::string>);

using lazy = decltype(std::declval<shi::doubles_view>() |
                      std::views::transform([](shi::numeric x) { return x * 2.0; }));
static_assert(shi::to_r_convertible<lazy>);
static_assert(shi::detail::call_result<lazy>);

// Owning containers convert, but an R error could skip their destructor.
static_assert(shi::to_r_convertible<std::vector<double>>);
static_assert(!shi::detail::call_result<std::vector<double>>);

struct owning
{
    ~owning() {}
};
template <>
struct shi::from_r<owning>
{
    static owning convert(SEXP) { return {}; }
};
static_assert(shi::from_r_convertible<owning>);
static_assert(!shi::detail::call_argument<owning>);
static_assert(!shi::detail::call_argument<const shi::doubles_view&>);

// Registration names.
static_assert(shi::detail::valid_call_names<"a", "b">());
static_assert(!shi::detail::valid_call_names<"a", "a">());
static_assert(!shi::detail::valid_call_names<"">());
