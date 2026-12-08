#!/bin/sh
# Run from the project root. Needs gcc, Pillow and Montserrat.
set -e
gcc -shared -fPIC -Wall -Werror -o /tmp/fuzzy.so src/c/unpack.c src/c/logic.c
PYTHONDONTWRITEBYTECODE=1 python3 tests/test.py /tmp/fuzzy.so
