library(shiexports)

stopifnot(
  is.environment(exports),
  identical(parent.env(exports), emptyenv()),
  identical(ls(exports), "twice"),
  identical(exports$twice(21L), 42L),
  !exists("api", asNamespace("shiexports"), inherits = FALSE)
)

stopifnot(
  bindingIsLocked("twice", exports),
  inherits(try(assign("twice", NULL, envir = exports), silent = TRUE), "try-error")
)
