#include <algorithm>
#include <array>
#include <cstddef>
#include <numeric>
#include <ranges>

#include <stdexcept>

#include <tada/shi/all>
#include <R_ext/Altrep.h>
#include <R_ext/Visibility.h>

namespace
{

using namespace tada::shi;

numeric total(doubles_view x) { return std::accumulate(x.begin(), x.end(), numeric{0.0}); }

auto scaled(doubles_view x, double k)
{
    return x | std::views::transform([k](numeric value) { return value * k; });
}

// NA is not positive: R's comparison gives NA, which is not TRUE.
int positives(integers_view x)
{
    return static_cast<int>(
        std::ranges::count_if(x, [](integer value) { return (value > 0).is_true(); }));
}

// Plain int view: NA is NA_INTEGER, here summed as a number.
double integer_total(vector_view<int> x) { return std::accumulate(x.begin(), x.end(), 0.0); }

// Not sized: the result conversion counts, then copies.
auto evens(vector_view<int> x)
{
    return x | std::views::filter([](int value) { return value % 2 == 0; });
}

integers_view copy_integers(integers_view x) { return x; }

auto reversed(integers_view x) { return x | std::views::reverse; }

integer nth(integers_view x, int i) { return x.begin()[i]; }

integer element(integers_view x, int i) { return x[i]; }

numeric checked_element(doubles_view x, int i) { return x.at(i); }

auto negated(logicals_view x)
{
    return x | std::views::transform([](logical value) { return !value; });
}

logical any_true(logicals_view x)
{
    return std::accumulate(x.begin(), x.end(), logical(false),
                           [](logical a, logical b) { return a | b; });
}

auto reversed_raws(raws_view x) { return x | std::views::reverse; }

// NA-aware arithmetic: NA propagates, overflow gives NA.
auto plus_one(vector_view<integer> x)
{
    return x | std::views::transform([](integer value) { return value + 1; });
}

auto halved(vector_view<numeric> x)
{
    return x | std::views::transform([](numeric value) { return value / 2.0; });
}

auto na_kinds(vector_view<numeric> x)
{
    return x | std::views::transform([](numeric value) {
               return value.is_na() ? 1 : value.is_nan() ? 2 : 0;
           });
}

integer as_integer(integer x) { return x; }
numeric as_numeric(numeric x) { return x; }

bool na_values_match(SEXP)
{
    return na_integer.to_r() == NA_INTEGER && R_IsNA(na_numeric.to_r()) &&
           numeric(NA_REAL).is_na() && !numeric(R_NaN).is_na() && numeric(R_NaN).is_nan();
}

bool contiguous(SEXP x) { return DATAPTR_OR_NULL(x) != nullptr; }

bool has_span(doubles_view x) { return x.span().has_value(); }

double as_double(double x) { return x; }
int as_int(int x) { return x; }
bool as_bool(bool x) { return x; }
logical as_logical(logical x) { return x; }

bool na_logical_matches(SEXP) { return na_logical.to_r() == NA_LOGICAL; }

// An ALTREP integer vector 1..n whose region reads return at most two
// elements, as R allows, and which has no data pointer.
R_altrep_class_t short_regions_class;

R_xlen_t short_regions_length(SEXP x) { return INTEGER_ELT(R_altrep_data1(x), 0); }

int short_regions_elt(SEXP, R_xlen_t i) { return static_cast<int>(i + 1); }

R_xlen_t short_regions_get_region(SEXP x, R_xlen_t i, R_xlen_t n, int* buffer)
{
    const R_xlen_t count = std::min({n, R_xlen_t{2}, short_regions_length(x) - i});
    for (R_xlen_t k = 0; k < count; ++k)
        buffer[k] = static_cast<int>(i + k + 1);
    return count;
}

SEXP short_regions(int n)
{
    return R_new_altrep(short_regions_class, Rf_ScalarInteger(n), R_NilValue);
}

// ALTREP logical and raw vectors of length n, with the same short region
// reads and no data pointer: any attempt to materialize them is an R error.
// Elements cycle through TRUE, FALSE, NA, and through the bytes 0..255.
R_altrep_class_t short_logicals_class;
R_altrep_class_t short_raws_class;

int short_logical_value(R_xlen_t i)
{
    const int values[] = {TRUE, FALSE, NA_LOGICAL};
    return values[i % 3];
}

Rbyte short_raw_value(R_xlen_t i) { return static_cast<Rbyte>(i % 256); }

int short_logicals_elt(SEXP, R_xlen_t i) { return short_logical_value(i); }

Rbyte short_raws_elt(SEXP, R_xlen_t i) { return short_raw_value(i); }

template <typename T, T (*value)(R_xlen_t)>
R_xlen_t short_get_region(SEXP x, R_xlen_t i, R_xlen_t n, T* buffer)
{
    const R_xlen_t count = std::min({n, R_xlen_t{2}, short_regions_length(x) - i});
    for (R_xlen_t k = 0; k < count; ++k)
        buffer[k] = value(i + k);
    return count;
}

SEXP short_logicals(int n)
{
    return R_new_altrep(short_logicals_class, Rf_ScalarInteger(n), R_NilValue);
}

SEXP short_raws(int n)
{
    return R_new_altrep(short_raws_class, Rf_ScalarInteger(n), R_NilValue);
}

logicals_view copy_logicals(logicals_view x) { return x; }
raws_view copy_raws(raws_view x) { return x; }

logical logical_element(logicals_view x, int i) { return x[i]; }
logical checked_logical_element(logicals_view x, int i) { return x.at(i); }
int raw_element(raws_view x, int i) { return std::to_integer<int>(x.begin()[i]); }

int raw_total(raws_view x)
{
    return std::accumulate(x.begin(), x.end(), 0,
                           [](int a, std::byte b) { return a + std::to_integer<int>(b); });
}

// TRUE, FALSE and NA counts, returned as an integer vector.
std::array<int, 3> logical_counts(logicals_view x)
{
    std::array<int, 3> counts{};
    for (logical value : x)
        ++counts[value.is_true() ? 0 : value.is_false() ? 1 : 2];
    return counts;
}

auto reversed_logicals(logicals_view x) { return x | std::views::reverse; }

logical logical_nth(logicals_view x, int i) { return x.begin()[i]; }

int checked_raw_element(raws_view x, int i) { return std::to_integer<int>(x.at(i)); }

// Clears the bits of each byte outside mask.
auto masked_raws(raws_view x, int mask)
{
    const auto m = static_cast<std::byte>(mask);
    return x | std::views::transform([m](std::byte value) { return value & m; });
}

// Totals over contiguous storage, or -1 without it.
int logical_span_true(logicals_view x)
{
    auto span = x.span();
    return span ? static_cast<int>(std::ranges::count(*span, TRUE)) : -1;
}

int raw_span_total(raws_view x)
{
    auto span = x.span();
    return span ? std::accumulate(span->begin(), span->end(), 0) : -1;
}

bool logicals_have_span(logicals_view x) { return x.span().has_value(); }
bool raws_have_span(raws_view x) { return x.span().has_value(); }

// A range that throws during result conversion, caught in C++: the
// conversion must leave R's protection stack balanced.
int caught_conversion_error(vector_view<int> x)
{
    auto throwing = x | std::views::transform([](int value) {
                        if (value == 2)
                            throw std::runtime_error("second element");
                        return value;
                    });
    try
    {
        to_r<decltype(throwing)>::convert(throwing);
    }
    catch (const std::runtime_error&)
    {
        return 1;
    }
    return 0;
}

} // namespace

extern "C" attribute_visible void R_init_shivectors(DllInfo* dll)
{
    short_regions_class = R_make_altinteger_class("short_regions", "shivectors", dll);
    R_set_altrep_Length_method(short_regions_class, short_regions_length);
    R_set_altinteger_Elt_method(short_regions_class, short_regions_elt);
    R_set_altinteger_Get_region_method(short_regions_class, short_regions_get_region);

    short_logicals_class = R_make_altlogical_class("short_logicals", "shivectors", dll);
    R_set_altrep_Length_method(short_logicals_class, short_regions_length);
    R_set_altlogical_Elt_method(short_logicals_class, short_logicals_elt);
    R_set_altlogical_Get_region_method(short_logicals_class,
                                       short_get_region<int, short_logical_value>);

    short_raws_class = R_make_altraw_class("short_raws", "shivectors", dll);
    R_set_altrep_Length_method(short_raws_class, short_regions_length);
    R_set_altraw_Elt_method(short_raws_class, short_raws_elt);
    R_set_altraw_Get_region_method(short_raws_class, short_get_region<Rbyte, short_raw_value>);

    register_routines(dll,
        dot_call<"total", &total>, dot_call<"scaled", &scaled>,
        dot_call<"positives", &positives>, dot_call<"integer_total", &integer_total>,
        dot_call<"evens", &evens>, dot_call<"copy_integers", &copy_integers>,
        dot_call<"reversed", &reversed>, dot_call<"nth", &nth>, dot_call<"element", &element>,
        dot_call<"checked_element", &checked_element>, dot_call<"negated", &negated>,
        dot_call<"any_true", &any_true>, dot_call<"reversed_raws", &reversed_raws>,
        dot_call<"contiguous", &contiguous>, dot_call<"has_span", &has_span>,
        dot_call<"as_double", &as_double>, dot_call<"as_int", &as_int>,
        dot_call<"as_bool", &as_bool>, dot_call<"as_logical", &as_logical>,
        dot_call<"na_logical_matches", &na_logical_matches>,
        dot_call<"plus_one", &plus_one>, dot_call<"halved", &halved>, dot_call<"na_kinds", &na_kinds>,
        dot_call<"as_integer", &as_integer>, dot_call<"as_numeric", &as_numeric>,
        dot_call<"na_values_match", &na_values_match>,
        dot_call<"short_regions", &short_regions>,
        dot_call<"short_logicals", &short_logicals>, dot_call<"short_raws", &short_raws>,
        dot_call<"copy_logicals", &copy_logicals>, dot_call<"copy_raws", &copy_raws>,
        dot_call<"logical_element", &logical_element>,
        dot_call<"checked_logical_element", &checked_logical_element>,
        dot_call<"raw_element", &raw_element>, dot_call<"raw_total", &raw_total>,
        dot_call<"logicals_have_span", &logicals_have_span>,
        dot_call<"raws_have_span", &raws_have_span>,
        dot_call<"logical_counts", &logical_counts>,
        dot_call<"reversed_logicals", &reversed_logicals>,
        dot_call<"logical_nth", &logical_nth>,
        dot_call<"checked_raw_element", &checked_raw_element>,
        dot_call<"masked_raws", &masked_raws>,
        dot_call<"logical_span_true", &logical_span_true>,
        dot_call<"raw_span_total", &raw_span_total>,
        dot_call<"caught_conversion_error", &caught_conversion_error>);
}
