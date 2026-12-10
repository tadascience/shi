library(shioptions)

value <- list(a = 1L, b = "R")
stopifnot(
  identical(.Call("identity_sexp", value, PACKAGE = "shioptions"), value),
  identical(.External("first_tag", answer = value, PACKAGE = "shioptions"), quote(answer)),
  is.null(.External("first_tag", value, PACKAGE = "shioptions")),
  is.null(.External("first_tag", PACKAGE = "shioptions")),
  # Dynamic lookup stays disabled: unregistered names are not found.
  inherits(
    try(.Call("R_init_shioptions", PACKAGE = "shioptions"), silent = TRUE),
    "try-error"
  )
)
