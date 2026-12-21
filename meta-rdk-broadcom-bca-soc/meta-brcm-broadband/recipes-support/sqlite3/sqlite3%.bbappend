# Force the .so file into the main package
FILES_lib${BPN} += "${libdir}/libsqlite3.so"

# Stop the -dev package from grabbing it (because -dev is processed before main)
FILES_lib${BPN}-dev:remove = "${libdir}/libsqlite3.so"

# Allow a non-versioned .so file in a non-dev package without throwing an error
INSANE_SKIP:lib${BPN} += "dev-so"
