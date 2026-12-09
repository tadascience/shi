stage <- tempfile("shi-")
dir.create(stage)
package <- file.path(stage, "tada.shi")
library_path <- file.path(stage, "library")
dir.create(library_path)
Sys.setenv(R_LIBS = library_path)

run <- function(command, args) {
  status <- system2(command, shQuote(args))
  if (status != 0L) {
    stop(command, " exited with status ", status, call. = FALSE)
  }
}

run("sh", c("tools/stage-r-package.sh", package))

r <- file.path(R.home("bin"), "R")
run(r, c("CMD", "INSTALL", package))
stopifnot(file.copy("tests/consumer", stage, recursive = TRUE))
run(r, c("CMD", "INSTALL", file.path(stage, "consumer")))
run(file.path(R.home("bin"), "Rscript"), c("--vanilla", "tests/consumer/tests/native.R"))

build <- file.path(stage, "build")
prefix <- file.path(stage, "prefix")
run("cmake", c("-S", ".", "-B", build, paste0("-DCMAKE_INSTALL_PREFIX=", prefix),
               "-DCMAKE_INSTALL_LIBDIR=lib", "-DCMAKE_INSTALL_INCLUDEDIR=include"))
run("cmake", c("--install", build))
installed <- file.path(prefix, "include", "tada", "shi")
packaged <- file.path(library_path, "tada.shi", "include", "tada", "shi")
installed_headers <- list.files(installed, recursive = TRUE)
stopifnot(
  length(installed_headers) > 0L,
  identical(installed_headers, list.files(packaged, recursive = TRUE)),
  identical(
    unname(tools::md5sum(file.path(installed, installed_headers))),
    unname(tools::md5sum(file.path(packaged, installed_headers)))
  )
)

consumer_build <- file.path(stage, "installed")
run("cmake", c("-S", "tests/installed", "-B", consumer_build,
               paste0("-Dshi_DIR=", file.path(prefix, "lib", "cmake", "shi")),
               paste0("-DR_INCLUDE_DIR=", R.home("include"))))
run("cmake", c("--build", consumer_build))

setwd(stage)
run(r, c("CMD", "build", "tada.shi"))
tarball <- list.files(pattern = "^tada[.]shi_.*[.]tar[.]gz$")
run(r, c("CMD", "check", "--no-manual", "--no-vignettes", tarball))
