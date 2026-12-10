ns <- asNamespace("shiapi")

value <- list(a = 1L, b = "R")
stopifnot(
  environmentIsLocked(ns$api),
  identical(ns$api$identity(value), value),
  identical(ns$.api_identity(value), value),
  identical(ns$api$first(value, NULL), value),
  identical(names(formals(ns$api$first)), c("value", "arg2")),
  identical(ns$api$second(NULL, value), value),
  is.null(ns$api$nothing()),
  is.null(ns$.api_nothing()),
  is.null(ns$api$hidden),
  !exists(".api_hidden", envir = ns)
)

error <- tryCatch(ns$api$fail(), error = identity)
stopifnot(
  inherits(error, "error"),
  identical(conditionMessage(error), "test C++ exception")
)
