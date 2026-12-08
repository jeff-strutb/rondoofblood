#!/usr/bin/env python3
"""
gen_refconst.py REFERENCE_SRC_DIR > refconst.h

The constants the reference's own routines carry for each stage overlay, taken from the reference C (not from the port): the
address of the stage lists' record table (ExpandStageLists*: expand_stage_lists(ADDR)), of the VRAM runs' table
(ExpandStageVramRuns*: expand_vram_runs(ADDR)) and of the block tables (SelectBlockTables*: BlockTables {bitmaps, numbers}).
terraincheck finds the same three places by reading the code in each overlay's own bytes and must agree with these where the
reference has the routine filed (the reference files each distinct routine once, so two overlays have no entry).
Each entry is keyed by the disc sector the overlay's routine is at (the @routine tag's sector).
"""
import re
import sys

root = sys.argv[1]


def read(p):
    return open(root + '/' + p).read()


out = []
for m in re.finditer(r'@routine (\w+):(\w+) ExpandStageLists(\w*)\n.*?return expand_stage_lists\((0x\w+)\)', read('system/stage_lists.c'), re.S):
    s, off, name, addr = m.groups()
    out.append(('LISTS', s, addr, 'system/stage_lists.c ExpandStageLists' + name))
for m in re.finditer(r'@routine (\w+):(\w+) ExpandStageVramRuns(\w*)\n.*?return expand_vram_runs\((0x\w+)\)', read('system/stage_vram_runs.c'), re.S):
    s, off, name, addr = m.groups()
    out.append(('RUNS', s, addr, 'system/stage_vram_runs.c ExpandStageVramRuns' + name))
src = read('system/vram_update.c')
for m in re.finditer(r'@routine (\w+):(\w+) SelectBlockTables(\w)\n.*?BlockTables tables = \{ (0x\w+), (0x\w+) \}', src, re.S):
    s, off, name, a, b = m.groups()
    out.append(('SELECT', s, a + ', ' + b, 'system/vram_update.c SelectBlockTables' + name))
for m in re.finditer(r'@routine (\w+):0B1 StartStageLists(\w*)\n.*?return StartStageListsAt\(LISTS_AT, (0x\w+), (0x\w+),', read('system/stage_start.c'), re.S):
    s, name, a, b = m.groups()
    out.append(('START', s, a + ', ' + b, 'system/stage_start.c StartStageLists' + name))
for f in ('system/stage_flow.c', 'system/stage_flow_b.c', 'system/stage_section_next.c'):
    for m in re.finditer(r'@routine (\w+):66A StageSectionNext(\w*)\n.*?return StageSectionNextAt\(r, (0x\w+)\)', read(f), re.S):
        s, name, a = m.groups()
        out.append(('ORDER', s, a, f + ' StageSectionNext' + name))
print('/* refconst.h: written by gen_refconst.py from the reference C; do not edit. */')
print('typedef struct RefConst { int kind; unsigned sector; unsigned a, b; const char *source; } RefConst;')
print('enum { REF_LISTS, REF_RUNS, REF_SELECT, REF_START, REF_ORDER };')
print('static const RefConst ref_consts[] = {')
for k, s, a, src_ in out:
    if k in ('SELECT', 'START'):
        x, y = a.split(', ')
        print('    { REF_%s, 0x%s, %s, %s, "%s" },' % (k, s, x, y, src_))
    else:
        print('    { REF_%s, 0x%s, %s, 0, "%s" },' % (k, s, a, src_))
print('};')
