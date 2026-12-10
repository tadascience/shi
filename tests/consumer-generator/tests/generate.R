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
  is.null(api$unavailable)
)
