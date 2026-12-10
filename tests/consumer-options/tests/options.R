library(shioptions)

value <- list(a = 1L, b = "R")
stopifnot(
  identical(.Call("identity_sexp", value, PACKAGE = "shioptions"), value),
  # Dynamic lookup stays disabled: unregistered names are not found.
  inherits(
    try(.Call("R_init_shioptions", PACKAGE = "shioptions"), silent = TRUE),
    "try-error"
  )
)
