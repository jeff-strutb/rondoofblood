#!/bin/sh
# portable.sh [CC [FLAGS...]]: the native game is plain C11 on the engine alone (docs/rondo/native/BUILD.md, "The game and the
# development aids"). Every game source (native/rondo/src less dev_*.c, and gen/) is compiled alone with -std=c11 -pedantic and
# RONDO_DEV unset, and no game file may include a header outside the C standard's. CC defaults to cc; a MinGW compiler
# (x86_64-w64-mingw32-gcc) compiles against Windows's headers with the Microsoft bit-field layout. NPCE_ROOT, the engine's
# checkout, defaults to ../nativepce beside the repository. Prints each problem; exits 1 if there is any.
here=$(cd "$(dirname "$0")/../rondo" && pwd)
npce=${NPCE_ROOT:-$(cd "$here/../../.." && pwd)/nativepce}
cc=${1:-cc}
[ $# -gt 0 ] && shift
[ -f "$npce/include/npce/npce.h" ] || { echo "portable.sh: set NPCE_ROOT to the nativepce checkout" >&2; exit 2; }
cd "$here" || exit 2
problems=0

# the C standard's own headers (C11 7.1.2), the only ones a game file includes
standard='assert|complex|ctype|errno|fenv|float|inttypes|iso646|limits|locale|math|setjmp|signal|stdalign|stdarg|stdatomic|stdbool|stddef|stdint|stdio|stdlib|stdnoreturn|string|tgmath|threads|time|uchar|wchar|wctype'
others=$(find src gen \( -name '*.c' ! -name 'dev_*.c' -o -name '*.h' \) -exec grep -HnE '^[[:space:]]*#[[:space:]]*include[[:space:]]*<' {} + |
         grep -vE "<($standard)\.h>")
if [ -n "$others" ]; then
    echo "$others"
    problems=1
fi

list=$(mktemp)
{ find src -name '*.c' ! -name 'dev_*.c'; ls gen/*.c; } | sort > "$list"
while read -r f; do
    "$cc" -std=c11 -pedantic -Wall -Wextra -Wvla "$@" -fsyntax-only -Isrc -I"$npce/include" "$f" 2>&1 | grep . && problems=1
done < "$list"
echo "portable.sh: $(wc -l < "$list" | tr -d ' ') game files with $cc: $([ $problems = 0 ] && echo clean || echo PROBLEMS)"
rm -f "$list"
exit $problems
