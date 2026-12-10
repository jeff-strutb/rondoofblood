#!/bin/sh
# design.sh: the sites of the original's design still in the native game's C (docs/rondo/native/PLAN.md section 8, "Native
# design"), as far as a search finds them. Rules 2 and 3 (a field holding another's value, a machine quirk kept) are mostly
# found by reading; this reports the forms a search can see. Prints each site, then a count per rule; exits 1 if any.
# --count prints only the counts.
here=$(cd "$(dirname "$0")/../rondo" && pwd)
cd "$here" || exit 2
quiet=0
[ "$1" = --count ] && quiet=1
total=0

report() {   # report RULE TITLE SITES
    sites=$3
    n=$(printf '%s' "$sites" | grep -c .)
    [ "$quiet" = 0 ] && [ "$n" -gt 0 ] && printf '%s\n' "$sites" | sed "s/^/rule $1: /"
    printf 'rule %s, %s: %s\n' "$1" "$2" "$n" >&2
    total=$((total + n))
}

files=$(find src gen -name '*.[ch]' ! -name 'dev_*' | sort)

# rule 1: an object slot written as a number (an index into the table, or a slot constant)
report 1 "object slots by number" \
    "$(grep -HnE 'g\.objects\[(0x[0-9A-Fa-f]+|[0-9]+)u?\]|#define[[:space:]]+SLOT_[A-Z0-9_]+[[:space:]]+(0x[0-9A-Fa-f]+|[0-9]+)u?' $files)"

# rule 3: the machine quirks the port names as helpers (each use is to become a named game rule or go)
report 3 "machine quirks kept as helpers" \
    "$(grep -HnE '\bobjects_loop_left_at\(' $files | grep -v 'void objects_loop_left_at')"

# rule 4: the original's instructions in comments
ops='LDA|LDX|LDY|STA|STX|STY|STZ|CLA|CLX|CLY|JSR|JMP|RTS|RTI|BCC|BCS|BEQ|BNE|BMI|BPL|BRA|TAX|TAY|TXA|TYA|ADC|SBC|ROL|ROR|ASL|LSR|PHA|PLA|PHX|PLX|PHY|PLY|SAX|SAY|SXY|TAM|TMA|TII|TIN|TAI|TDD|TIA|CPX|CPY|INX|INY|DEX|DEY'
report 4 "6502 instructions in comments" "$(grep -HnE "(/\*|//|^[[:space:]]*\*).*\b($ops)\b" $files)"

echo "design.sh: $total sites" >&2
[ "$total" = 0 ]
