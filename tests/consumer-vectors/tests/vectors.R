library(shivectors)

fails_with <- function(expr, pattern) {
  message <- tryCatch({ expr; NA_character_ }, error = conditionMessage)
  !is.na(message) && grepl(pattern, message)
}

# Ordinary vectors, range algorithms and lazy results.
x <- c(1.5, -2, 4)
stopifnot(
  identical(total(x), 3.5),
  identical(total(numeric()), 0),
  identical(scaled(x, 2), c(3, -4, 8)),
  identical(scaled(numeric(), 2), numeric()),
  identical(positives(c(-1L, 0L, 3L, 5L)), 2L),
  identical(evens(c(1L, 2L, 4L, 7L)), c(2L, 4L)),
  identical(reversed_raws(as.raw(1:3)), as.raw(3:1)),
  has_span(x)
)

# Element access.
stopifnot(
  identical(element(c(5L, 6L, 7L), 1L), 6L),
  identical(checked_element(x, 2L), 4),
  fails_with(checked_element(x, 3L), "out of range")
)

# The short view names are NA-aware.
stopifnot(
  identical(total(c(1, NA, 2)), NA_real_),
  identical(scaled(c(1, NA, NaN), 2), c(2, NA, NaN)),
  identical(positives(c(NA, -1L, 3L)), 1L),
  identical(element(c(5L, NA, 7L), 1L), NA_integer_),
  identical(checked_element(c(1, NA), 1L), NA_real_)
)

# Logical values and three-valued logic.
stopifnot(
  na_logical_matches(NULL),
  identical(negated(c(TRUE, FALSE, NA)), c(FALSE, TRUE, NA)),
  identical(any_true(c(FALSE, NA)), NA),
  identical(any_true(c(FALSE, NA, TRUE)), TRUE),
  identical(any_true(logical()), FALSE)
)

# NA-aware integer and numeric.
stopifnot(
  na_values_match(NULL),
  identical(plus_one(c(1L, NA, .Machine$integer.max)), c(2L, NA, NA)),
  identical(halved(c(3, NA, NaN)), c(1.5, NA, NaN)),
  is.na(halved(NA_real_)) && !is.nan(halved(NA_real_)),
  identical(na_kinds(c(1, NA, NaN)), c(0L, 1L, 2L)),
  identical(as_integer(NA_integer_), NA_integer_),
  identical(as_integer(7), 7L),
  identical(as_numeric(42L), 42),
  identical(as_numeric(NA_integer_), NA_real_),
  identical(plus_one(seq_len(70L)), seq_len(70L) + 1L)
)

# Scalar conversions.
stopifnot(
  identical(as_double(42L), 42),
  identical(as_double(NA_integer_), NA_real_),
  identical(as_double(2.5), 2.5),
  identical(as_int(3), 3L),
  identical(as_int(NA_real_), NA_integer_),
  identical(as_int(-2147483647), -2147483647L),
  identical(as_logical(NA), NA),
  identical(as_bool(TRUE), TRUE),
  fails_with(as_double("1"), "length-one double or integer"),
  fails_with(as_double(c(1, 2)), "length 2"),
  fails_with(as_double(TRUE), "got a logical"),
  fails_with(as_int(2.5), "whole double"),
  fails_with(as_int(3e9), "whole double"),
  fails_with(as_bool(NA), "got NA"),
  fails_with(total(1L), "expected a double vector, got integer")
)

# ALTREP compact sequences: traversal reads regions and never materializes.
# Expected values come from a separate copy: some R functions materialize.
for (n in c(2L, 63L, 64L, 65L, 1000L)) {
  s <- seq_len(n)
  expected <- as.integer(seq_len(n) + 0L)
  stopifnot(!contiguous(s))
  results <- list(
    integer_total(s), copy_integers(s), reversed(s), evens(s),
    nth(s, n - 1L), element(s, n - 1L)
  )
  stopifnot(
    !contiguous(s),
    identical(results[[1]], sum(as.double(expected))),
    identical(results[[2]], expected),
    identical(results[[3]], rev(expected)),
    identical(results[[4]], expected[expected %% 2L == 0L]),
    identical(results[[5]], n),
    identical(results[[6]], n)
  )
}
d <- 1e10:(1e10 + 199)
expected <- 1e10 + 0:199
stopifnot(!contiguous(d), !has_span(d))
results <- list(total(d), scaled(d, 1))
stopifnot(
  !contiguous(d),
  identical(results[[1]], sum(expected)),
  identical(results[[2]], expected)
)

# Garbage collection while results are filled from lazy ranges.
gctorture(TRUE)
tryCatch(
  stopifnot(
    identical(scaled(c(1, 2, 3), 2), c(2, 4, 6)),
    identical(reversed(seq_len(70L)), rev(seq_len(70L)) + 0L)
  ),
  finally = gctorture(FALSE)
)

# Region reads may return fewer elements than requested.
for (n in c(1L, 8L, 65L, 130L)) {
  s <- short_regions(n)
  stopifnot(
    !contiguous(s),
    identical(integer_total(s), as.double(sum(seq_len(n)))),
    identical(copy_integers(s), seq_len(n)),
    identical(reversed(s), rev(seq_len(n)))
  )
}

# logicals_view and raws_view over ordinary vectors: every access path, on
# lengths around the 64-element region buffer, and empty vectors.
for (n in c(0L, 1L, 63L, 64L, 65L, 200L)) {
  i <- seq_len(n) - 1L
  lgl <- c(TRUE, NA, FALSE, FALSE)[i %% 4L + 1L]
  raw <- as.raw((i * 37L) %% 256L)
  stopifnot(
    contiguous(lgl), logicals_have_span(lgl),
    contiguous(raw), raws_have_span(raw),
    identical(copy_logicals(lgl), lgl),
    identical(negated(lgl), !lgl),
    identical(reversed_logicals(lgl), rev(lgl)),
    identical(any_true(lgl), n > 0L),
    identical(logical_counts(lgl),
              c(sum(lgl, na.rm = TRUE), sum(!lgl, na.rm = TRUE), sum(is.na(lgl)))),
    identical(logical_span_true(lgl), sum(lgl, na.rm = TRUE)),
    identical(copy_raws(raw), raw),
    identical(reversed_raws(raw), rev(raw)),
    identical(masked_raws(raw, 0x0FL), raw & as.raw(0x0F)),
    identical(raw_total(raw), sum(as.integer(raw))),
    identical(raw_span_total(raw), sum(as.integer(raw)))
  )
  if (n > 0L) {
    stopifnot(
      identical(logical_element(lgl, n - 1L), lgl[[n]]),
      identical(logical_nth(lgl, n - 1L), lgl[[n]]),
      identical(checked_logical_element(lgl, 0L), lgl[[1L]]),
      identical(raw_element(raw, n - 1L), as.integer(raw[[n]])),
      identical(checked_raw_element(raw, 0L), as.integer(raw[[1L]]))
    )
  }
  stopifnot(
    fails_with(checked_logical_element(lgl, n), "out of range"),
    fails_with(checked_logical_element(lgl, -1L), "out of range"),
    fails_with(checked_raw_element(raw, n), "out of range"),
    fails_with(checked_raw_element(raw, -1L), "out of range")
  )
}

# Every byte value round-trips, and NA logicals stay NA.
stopifnot(
  identical(copy_raws(as.raw(0:255)), as.raw(0:255)),
  identical(negated(NA), NA),
  identical(any_true(c(NA, NA)), NA),
  identical(any_true(c(FALSE, FALSE)), FALSE),
  identical(logical_counts(logical()), c(0L, 0L, 0L))
)

# The views check the type, with no coercion.
stopifnot(
  fails_with(copy_logicals(1L), "expected a logical vector, got integer"),
  fails_with(copy_logicals(0), "expected a logical vector, got double"),
  fails_with(copy_logicals(NULL), "expected a logical vector, got NULL"),
  fails_with(copy_raws(1L), "expected a raw vector, got integer"),
  fails_with(copy_raws("a"), "expected a raw vector, got character")
)

# Garbage collection while results are filled from the views.
gctorture(TRUE)
tryCatch(
  stopifnot(
    identical(copy_logicals(c(TRUE, NA, FALSE)), c(TRUE, NA, FALSE)),
    identical(negated(c(TRUE, NA)), c(FALSE, NA)),
    identical(masked_raws(as.raw(c(0xFF, 0x12)), 0xF0L), as.raw(c(0xF0, 0x10))),
    identical(reversed_raws(as.raw(1:3)), as.raw(3:1))
  ),
  finally = gctorture(FALSE)
)

# ALTREP logical and raw vectors without a data pointer, with short region
# reads. They cannot be materialized, so these also check that no access
# path does. Expected values are built independently.
for (n in c(1L, 8L, 65L, 130L)) {
  i <- seq_len(n) - 1L
  lgl <- c(TRUE, FALSE, NA)[i %% 3L + 1L]
  raw <- as.raw(i %% 256L)
  l <- short_logicals(n)
  r <- short_raws(n)
  stopifnot(
    !contiguous(l), !logicals_have_span(l),
    !contiguous(r), !raws_have_span(r),
    identical(copy_logicals(l), lgl),
    identical(negated(l), !lgl),
    identical(any_true(l), TRUE),
    identical(logical_element(l, n - 1L), lgl[[n]]),
    identical(checked_logical_element(l, n - 1L), lgl[[n]]),
    fails_with(checked_logical_element(l, n), "out of range"),
    identical(copy_raws(r), raw),
    identical(reversed_raws(r), rev(raw)),
    identical(raw_element(r, n - 1L), as.integer(raw[[n]])),
    identical(raw_total(r), sum(as.integer(raw)))
  )
}

# A C++ exception during result conversion keeps the protection stack
# balanced. R reports an imbalance on stderr, not as a condition.
output <- system2(
  file.path(R.home("bin"), "Rscript"),
  c("--vanilla", "-e", shQuote("stopifnot(shivectors::caught_conversion_error(1:3) == 1L)")),
  stdout = TRUE, stderr = TRUE
)
stopifnot(
  is.null(attr(output, "status")),
  !any(grepl("stack imbalance", output, fixed = TRUE))
)
