api <- asNamespace("shigenerator")$api
value <- list(x = 1L)

stopifnot(
  identical(names(formals(api$identity)), "value"),
  identical(api$identity(value), value),
  identical(api$configured(value), value),
  identical(with(api, { sum_integers(40L, 2L) }), 42),
  identical(api$second(NULL, value), value),
  identical(names(formals(api$sum_integers)), "..."),
  identical(api$sum_integers(), 0),
  identical(api$sum_integers(first = 40L, 2L), 42),
  identical(do.call(api$sum_integers, as.list(rep(1L, 100))), 100),
  is.null(api$unavailable),
  identical(api$total(c(40, 2)), 42),
  identical(api$integer_sum(c(40L, 2L)), 42L),
  identical(api$integer_sum(c(40L, NA)), NA_integer_),
  identical(api$either(FALSE, NA), NA),
  identical(api$either(NA, TRUE), TRUE),
  identical(api$twice(21L), 42L),
  identical(names(formals(api$either)), c("left", "right"))
)
