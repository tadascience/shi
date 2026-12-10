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

# R caps error messages at warning.length - 1 bytes. shi must not cut them
# shorter than R does at its maximum.
message_of <- function(length) {
  conditionMessage(tryCatch(fail_with_length(length), error = identity))
}
old <- options(warning.length = 8170L)
long <- message_of(10000L)
stopifnot(
  identical(message_of(8000L), strrep("x", 8000L)),
  nchar(long) >= 8000L,
  identical(long, strrep("x", nchar(long)))
)
options(old)

gctorture(TRUE)
tryCatch(
  stopifnot(identical(identity_sexp(list(value)), list(value))),
  finally = gctorture(FALSE)
)
