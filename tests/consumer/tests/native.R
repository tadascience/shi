library(shiconsumer)

value <- list(a = 1L, b = "R")
stopifnot(
  identical(identity_sexp(value), value),
  identical(first(value, NULL), value),
  is.null(nothing()),
  inherits(try(.Call("nothing", PACKAGE = "shiconsumer"), silent = TRUE), "try-error"),
  inherits(try(.Call(shiconsumer:::C_first, value), silent = TRUE), "try-error")
)

error <- tryCatch(fail(), error = identity)
stopifnot(
  inherits(error, "error"),
  identical(conditionMessage(error), "test C++ exception"),
  identical(identity_sexp(value), value)
)

gctorture(TRUE)
tryCatch(
  stopifnot(identical(identity_sexp(list(value)), list(value))),
  finally = gctorture(FALSE)
)
