# plume-build-tuning.inc
#
# CORE-2369: Build-host resource tuning.
#
# Background
# ----------
# The RDK-B 2026Q1 tree builds a full Rust/LLVM toolchain from source
# (rust-llvm-native, rust-native, cargo-native, libstd-rs) plus clang-native,
# on top of other heavy recipes such as mariadb and boost. Upstream oe-core
# sizes both parallelism knobs from the CPU count:
#
#   BB_NUMBER_THREADS ?= "${@oe.utils.cpu_count()}"     # recipes in flight
#   PARALLEL_MAKE     ?= "-j ${@oe.utils.cpu_count()}"  # jobs inside a recipe
#
# and oe.utils.cpu_count() caps at 64. On the 64-core CI builder that is
# 64 recipes x -j64, which multiplied across concurrent Jenkins executors
# exhausted the 128 GB node and tripped the OOM killer.
#
# What the measurements showed
# ----------------------------
# A full clean build was profiled (buildstats + PSI sampling). Two recipes
# dominate the critical path, and their memory profile is not what a naive
# reading suggests:
#
#   recipe               cpu-time   peak RSS of the heaviest child process
#   clang-native         13070 s    2.05 GB
#   rust-llvm-native      7417 s    3.06 GB
#
# The GB-scale figures are a *single* process each -- the link step. The many
# concurrent C++ compiles are far smaller. So the memory risk is concentrated
# in a handful of link jobs, not in compile width.
#
# An earlier revision of this file capped PARALLEL_MAKE to -j4 on exactly these
# recipes. That throttled the critical path (clang-native alone ran for 62 min
# at an effective -j3.5, while most of the machine sat idle) for almost no
# memory benefit, and inflated total build time from ~45 min to 77 min.
#
# Strategy
# --------
# Constrain what actually consumes the memory, and leave throughput alone:
#
#   1. Bound the *product* of concurrency (BB_NUMBER_THREADS x PARALLEL_MAKE)
#      rather than crippling any single recipe. Both scale with the host and
#      are capped, so small dev machines are unaffected while the 64-core CI
#      builder no longer reaches 64 x -j64.
#   2. Cap LLVM *link* jobs specifically (LLVM_PARALLEL_LINK_JOBS, set on the
#      LLVM-based recipes below). This targets the GB-scale processes while
#      leaving compilation fully parallel.
#   3. PSI pressure regulation (BB_PRESSURE_MAX_*) as a dynamic safety net. It
#      holds off *starting* new tasks while the kernel reports stalling. It only
#      throttles below the ceiling in (1), never raises it, and BitBake ignores
#      it when a single task is active -- hence (1) and (2) remain necessary.
#
# Tuning
# ------
# Every knob below can be set from the environment; nothing here needs editing
# to retune a build host. Two mechanisms are in play:
#
#   BB_NUMBER_THREADS, PARALLEL_MAKE
#       Read directly from BB_ORIGENV (see below), so an explicit setting wins
#       unconditionally. This is what CI currently uses.
#
#   PLUME_BB_NUMBER_THREADS, PLUME_PARALLEL_MAKE,
#   PLUME_LLVM_PARALLEL_LINK_JOBS, BB_PRESSURE_MAX_{MEMORY,IO,CPU}
#       Plain '?=' below, so they are overridable provided the name reaches
#       BitBake's datastore. BitBake scrubs its environment, so these names are
#       listed in _bb_passthrough_vars in the top-level Makefile, which exports
#       them into BB_ENV_PASSTHROUGH_ADDITIONS when set. Overriding the PLUME_*
#       defaults rather than BB_NUMBER_THREADS/PARALLEL_MAKE keeps the
#       host-scaling behaviour while changing the caps.
#
# Setting them in local.conf also works, since this file is required from the
# end of it and the defaults here are weak assignments.
#
# Examples:
#   make CONFIG=... build PLUME_BB_NUMBER_THREADS=8 PLUME_PARALLEL_MAKE="-j 8"
#   BB_PRESSURE_MAX_MEMORY=200 make CONFIG=... build   # back off sooner

# Scale with the host, but cap so that a very large builder does not spawn a
# pathological number of processes. On a 24-core dev box this yields 12 x -j16;
# on the 64-core CI builder likewise 12 x -j16, versus the stock 64 x -j64.
PLUME_BB_NUMBER_THREADS ?= "${@oe.utils.cpu_count(at_most=12)}"
PLUME_PARALLEL_MAKE     ?= "-j ${@oe.utils.cpu_count(at_most=16)}"

# An explicit environment setting always wins. The value is read from
# BB_ORIGENV rather than from the variable itself, so this definition cannot
# recurse into itself. BB_ORIGENV holds an unfiltered copy of the invoking
# environment (bitbake's UI passes os.environ verbatim to the server, which
# stores it as-is), so the override does not depend on the name being listed in
# BB_ENV_PASSTHROUGH_ADDITIONS and works even for variables BitBake would
# otherwise scrub.
PLUME_ENV_BB_NUMBER_THREADS := "${@(d.getVar('BB_ORIGENV', False).getVar('BB_NUMBER_THREADS') or '') if d.getVar('BB_ORIGENV', False) else ''}"
PLUME_ENV_PARALLEL_MAKE     := "${@(d.getVar('BB_ORIGENV', False).getVar('PARALLEL_MAKE') or '') if d.getVar('BB_ORIGENV', False) else ''}"

# Assigned with '=' on purpose: this file is required from the end of
# local.conf, so the upstream 'BB_NUMBER_THREADS ?= cpu_count()' has already
# taken effect and a weak assignment here would be a no-op.
BB_NUMBER_THREADS = "${@d.getVar('PLUME_ENV_BB_NUMBER_THREADS') or d.getVar('PLUME_BB_NUMBER_THREADS')}"
PARALLEL_MAKE     = "${@d.getVar('PLUME_ENV_PARALLEL_MAKE') or d.getVar('PLUME_PARALLEL_MAKE')}"

# Number of concurrent LLVM link jobs. Linking is where the multi-GB processes
# are: measured on a clean build, the heaviest child process of clang-native
# do_compile peaked at 2.05 GB and rust-llvm-native at 3.06 GB, each a single
# linker process, while the surrounding C++ compiles are far smaller. Neither
# recipe sets this upstream, so linking ran at the full PARALLEL_MAKE width.
#
# rust-llvm additionally builds the combined libLLVM dylib
# (-DLLVM_BUILD_LLVM_DYLIB=ON -DLLVM_LINK_LLVM_DYLIB=ON), whose link is heavier
# still.
#
# Capping only the link stage leaves compilation fully parallel, so this costs
# almost no build time -- unlike capping PARALLEL_MAKE, which throttles the
# thousands of compile jobs too and puts these critical-path recipes on the
# wall clock.
#
# Applied here with pn- overrides rather than via bbappends, to keep this change
# confined to distro configuration and leave the recipes themselves untouched.
PLUME_LLVM_PARALLEL_LINK_JOBS ?= "2"

EXTRA_OECMAKE:append:pn-clang                = " -DLLVM_PARALLEL_LINK_JOBS=${PLUME_LLVM_PARALLEL_LINK_JOBS}"
EXTRA_OECMAKE:append:pn-clang-native         = " -DLLVM_PARALLEL_LINK_JOBS=${PLUME_LLVM_PARALLEL_LINK_JOBS}"
EXTRA_OECMAKE:append:pn-rust-llvm            = " -DLLVM_PARALLEL_LINK_JOBS=${PLUME_LLVM_PARALLEL_LINK_JOBS}"
EXTRA_OECMAKE:append:pn-rust-llvm-native     = " -DLLVM_PARALLEL_LINK_JOBS=${PLUME_LLVM_PARALLEL_LINK_JOBS}"

# PSI-based pressure regulation (requires readable /proc/pressure/*; BitBake
# degrades gracefully with a note if unavailable). Values are microseconds of
# stall accumulated per ~1 s poll, so 1000 = 0.1% of the interval.
#
# Memory is held tight: on a healthy build memory stalling should be close to
# zero, and sustained reclaim stalling is precisely the precursor to the OOM
# kill this ticket is about. IO is given far more slack because a Yocto build
# is legitimately IO-heavy and throttling on it costs throughput for no memory
# benefit. CPU pressure is intentionally left unset -- saturating the CPU is
# the goal, not something to back off from.
BB_PRESSURE_MAX_MEMORY ?= "1000"
BB_PRESSURE_MAX_IO     ?= "10000"
