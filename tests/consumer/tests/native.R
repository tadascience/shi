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
  stopifnot(
    identical(identity_sexp(list(value)), list(value)),
    is.null(.Call(shiconsumer:::C_lock, "api"))
  ),
  finally = gctorture(FALSE)
)

# R_init_shiconsumer() locked the lazy-loaded api environment.
api <- shiconsumer:::api
stopifnot(
  environmentIsLocked(api),
  bindingIsLocked("identity", api),
  identical(api$identity(value), value)
)

# lock_r_functions() looks only in the namespace itself, not in the
# environments it inherits from, here the global environment.
decoy <- new.env()
decoy$f <- function() NULL
assign("decoy", decoy, envir = globalenv())
stopifnot(
  inherits(try(.Call(shiconsumer:::C_lock, "decoy"), silent = TRUE), "try-error"),
  !environmentIsLocked(decoy),
  !bindingIsLocked("f", decoy)
)
rm(decoy, envir = globalenv())
