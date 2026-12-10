ns <- asNamespace("shiapi")

value <- list(a = 1L, b = "R")
stopifnot(
  identical(ns$identity(value), value),
  identical(ns$api$identity(value), value),
  identical(ns$first(value, NULL), value),
  identical(names(formals(ns$first)), c("value", "arg2")),
  identical(ns$second(NULL, value), value),
  is.null(ns$nothing()),
  is.null(ns$api$nothing()),
  !exists("hidden", envir = ns),
  is.null(ns$api$hidden)
)

error <- tryCatch(ns$fail(), error = identity)
stopifnot(
  inherits(error, "error"),
  identical(conditionMessage(error), "test C++ exception")
)
