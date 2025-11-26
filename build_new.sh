#!/usr/bin/bash
# Minimal cmake command to build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=1 \
  -DCMAKE_VERBOSE_MAKEFILE=1
cmake --build build -- -j

# The following were added to MCL_COMPILE_OPTIONS in CMakeLists.txt
#   -DCMAKE_C_FLAGS="-march=znver3 -Ofast -flto -fomit-frame-pointer -fstrict-aliasing" \
#   -DCMAKE_CXX_FLAGS="-march=znver3 -Ofast -flto -fomit-frame-pointer -fstrict-aliasing" \

# NOTE: I have set MCL_USE_OMP as default ON in CMakeLists.txt
# -DMCL_USE_OMP=1
# There doesn't seem to be any difference building with MCL_USE_OMP ON or OFF...
# The user has to set -DMCL_USE_OMP=1, and as long as this is done, then it
# doesn't matter whether -DMCL_USE_OMP=1 or 0 was used for a cmake build...

# TODO figure out what -DMCL_USE_LLVM=ON enables, whether clang[++] is actually
# being used, an if there are issues building without it