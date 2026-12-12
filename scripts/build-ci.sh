#!/usr/bin/env bash
set -euo pipefail

llvm_prefix="$(brew --prefix llvm)"
export PATH="$llvm_prefix/bin:$PATH"
export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1

npm ci --prefix ui
npm run build --prefix ui

CC=clang CXX=clang++ cmake -S . -B build-ci \
  -DBUILD_TESTING=ON -DENABLE_SANITIZERS=ON
cmake --build build-ci --parallel 2
ctest --test-dir build-ci --output-on-failure --no-tests=error

git ls-files -z -- 'src/**/*.cpp' 'src/**/*.h' |
  xargs -0 clang-format --dry-run --Werror

git ls-files -z -- 'src/**/*.cpp' |
  xargs -0 clang-tidy -p build-ci --quiet --header-filter="$PWD/src/"

iwyu_tool.py -p build-ci "$PWD/src" -- \
  -Xiwyu --error \
  -Xiwyu "--mapping_file=$PWD/.iwyu.imp" \
  -Xiwyu "--check_also=$PWD/src/*"

printf '\nAll checks passed.\n'
