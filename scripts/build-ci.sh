#!/usr/bin/env bash
set -euo pipefail

phases=(
  "Set up tools"
  "Install UI dependencies"
  "Build UI"
  "Configure CMake"
  "Build C++"
  "Run tests"
  "Check clang-format"
  "Check clang-tidy"
  "Check include-what-you-use"
)
results=(SKIPPED SKIPPED SKIPPED SKIPPED SKIPPED SKIPPED SKIPPED SKIPPED SKIPPED)

print_summary() {
  local exit_code=$? i color
  printf '\nCI summary:\n'
  for ((i = 0; i < ${#phases[@]}; i++)); do
    case "${results[i]}" in
      PASSED) color=$'\033[32m' ;;
      FAILED) color=$'\033[31m' ;;
      *) color=$'\033[33m' ;;
    esac
    printf '  %s%-7s\033[0m %s\n' "$color" "${results[i]}" "${phases[i]}"
  done
  if ((exit_code == 0)); then
    printf '\nAll checks passed.\n'
  fi
}
trap print_summary EXIT

run_phase() {
  local index=$1
  shift
  printf '\n\033[1;36m==> %s\033[0m\n' "${phases[index]}"
  results[index]=FAILED
  "$@"
  results[index]=PASSED
}

setup_tools() {
  local llvm_prefix
  llvm_prefix="$(brew --prefix llvm)"
  export PATH="$llvm_prefix/bin:$PATH"
  export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
}

check_format() {
  git ls-files -z -- 'src/**/*.cpp' 'src/**/*.h' |
    xargs -0 clang-format --dry-run --Werror
}

check_tidy() {
  git ls-files -z -- 'src/**/*.cpp' |
    xargs -0 clang-tidy -p build-ci --quiet --header-filter="$PWD/src/"
}

run_phase 0 setup_tools
run_phase 1 npm ci --prefix ui
run_phase 2 npm run build --prefix ui
run_phase 3 env CC=clang CXX=clang++ cmake -S . -B build-ci \
  -DBUILD_TESTING=ON -DENABLE_SANITIZERS=ON
run_phase 4 cmake --build build-ci --parallel 2
run_phase 5 ctest --test-dir build-ci --output-on-failure --no-tests=error
run_phase 6 check_format
run_phase 7 check_tidy
run_phase 8 iwyu_tool.py -p build-ci "$PWD/src" -- \
  -Xiwyu --error \
  -Xiwyu "--mapping_file=$PWD/.iwyu.imp" \
  -Xiwyu "--check_also=$PWD/src/*"
