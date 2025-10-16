#!/usr/bin/env bash

set -e

find src tests -type f \( -name "*.cpp" -o -name "*.hpp" \) -exec clang-format -style=file -i {} +
