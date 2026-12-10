api <- asNamespace("shigenerator")$api
value <- list(x = 1L)

stopifnot(
  identical(names(formals(api$identity)), "value"),
  identical(api$identity(value), value),
  identical(api$configured(value), value),
  identical(api$second(NULL, value), value),
  is.null(api$unavailable)
)
