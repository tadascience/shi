identity_sexp <- function(x) .Call(C_identity_sexp, x)

first <- function(x, y) .Call(C_first, x, y)

nothing <- function() .Call(C_nothing)

fail <- function() .Call(C_fail)
