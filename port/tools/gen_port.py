#!/usr/bin/env python3
"""Generate the native PC build of the decompiled game code.

Philosophy (same as OpenRAC for Ratchet & Clank): the *decompiled C source*
is compiled natively for the host CPU. Nothing is emulated or interpreted.
Only the hardware/OS boundary is replaced by a platform layer:

* GBA memory regions are mapped at their real addresses in the host process
  (see port/gba_runtime.c), so the game's 32-bit pointers work unchanged.
* Stores are routed through gba_w8/16/32 so MMIO side effects (DMA, VRAM byte
  write semantics) are applied by the platform layer.
* Indirect calls through GBA code addresses (C++ vtables, callbacks, IRQ
  handlers) are resolved through a generated address -> native function table.
* BIOS SWIs become calls into native C implementations.
* Addressed stack frames live in a low-memory arena so their addresses fit the
  game's 32-bit pointer model.

Input:  build/lift_equiv/report.json + build/lift_equiv/func_*.c
Output: port/gen/*.c, port/gen/port_dispatch.c, port/gen/port_stubs.c
"""
import json
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
LIFT = os.path.join(ROOT, 'build', 'lift_equiv')
OUT = os.path.join(ROOT, 'port', 'gen')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import lift_cfg
from lift_thumb import Unsupported

DEF_RE = re.compile(r'^(?:unsigned long long|unsigned int|void)\s+(func_[0-9A-F]{8})\s*\(')
EXTERN_RE = re.compile(r'^extern\s+(.+?)\s+(func_[0-9A-F]{8})\s*\((.*)\);\s*$')
CALLBACK_RE = re.compile(r'\(\((?:Callback\d?)\)(\w+)\)\(([^()]*)\)')
ARM_TAIL_RE = re.compile(r'\(\(unsigned int \(\*\)\(unsigned int, unsigned int, unsigned int, unsigned int\)\)(\w+)\)\(([^()]*)\)')
FRAME_RE = re.compile(r'^(\s*)volatile unsigned int frame\[(\d+)\];\s*$')
STORE_RE = re.compile(r'^(\s*)\*\(volatile (unsigned int|unsigned short|unsigned char|signed short|short|signed char|int) \*\)(.+) = (.+);\s*$')
LOAD_PREFIX_RE = re.compile(r'\*\(volatile (unsigned int|unsigned short|unsigned char|signed short|short|signed char|int) \*\)')
WIDTH = {'unsigned int': 32, 'int': 32, 'unsigned short': 16, 'signed short': 16, 'short': 16,
         'unsigned char': 8, 'signed char': 8}
READ_FN = {'unsigned int': 'gba_r32', 'int': 'gba_r32',
           'unsigned short': 'gba_r16', 'signed short': 'gba_rs16', 'short': 'gba_rs16',
           'unsigned char': 'gba_r8', 'signed char': 'gba_rs8'}


def rewrite_loads(line):
    while True:
        m = LOAD_PREFIX_RE.search(line)
        if not m:
            return line
        fn = READ_FN[m.group(1)]
        pos = m.end()
        if pos < len(line) and line[pos] == '(':
            depth, i = 0, pos
            while i < len(line):
                if line[i] == '(':
                    depth += 1
                elif line[i] == ')':
                    depth -= 1
                    if depth == 0:
                        i += 1
                        break
                i += 1
            expr = line[pos:i]
            line = line[:m.start()] + ('%s((uint32_t)(uintptr_t)%s)' % (fn, expr)) + line[i:]
        else:
            m2 = re.match(r'&frame\[\d+\]|\w+', line[pos:])
            if not m2:
                return line
            expr = m2.group(0)
            line = line[:m.start()] + ('%s((uint32_t)(uintptr_t)(%s))' % (fn, expr)) + line[pos + m2.end():]


def pad_args(args):
    parts = [a.strip() for a in args.split(',') if a.strip()]
    parts += ['0u'] * (4 - len(parts))
    return ', '.join(parts[:4])


def transform(text):
    lines = text.splitlines()
    out = []
    started = False
    for line in lines:
        if line.startswith('typedef unsigned int (*Callback'):
            continue
        if re.match(r'^static .*bios_\w+\(.*\);\s*$', line):
            continue
        if not started and DEF_RE.match(line):
            started = True
        if started and line == '}':
            out.append(line)
            break  # drop trailing inline-asm BIOS helper definitions
        m = FRAME_RE.match(line)
        if m:
            out.append('%sGBA_FRAME(frame, %s);' % (m.group(1), m.group(2)))
            continue
        m = STORE_RE.match(line)
        if m:
            indent, ctype, addr, value = m.groups()
            out.append('%sgba_w%d((uint32_t)(uintptr_t)%s, (uint%d_t)(%s));' % (
                indent, WIDTH[ctype], addr, WIDTH[ctype], value))
            continue
        line = rewrite_loads(line)
        line = CALLBACK_RE.sub(lambda m: 'gba_call(%s, %s)' % (m.group(1), pad_args(m.group(2))), line)
        line = ARM_TAIL_RE.sub(lambda m: 'gba_call(%s, %s)' % (m.group(1), pad_args(m.group(2))), line)
        out.append(line)
    return '#include "port_game.h"\n' + '\n'.join(out) + '\n'


def main():
    report = json.load(open(os.path.join(LIFT, 'report.json')))['functions']
    os.makedirs(OUT, exist_ok=True)
    for name in os.listdir(OUT):
        if name.endswith('.c'):
            os.remove(os.path.join(OUT, name))

    defined = {}
    externs = {}
    for f in report:
        if f['status'] not in ('verified', 'partial', 'unexercised') or not f.get('source'):
            continue
        src = os.path.join(LIFT, f['source'])
        if not os.path.exists(src):
            continue
        text = open(src).read()
        name = None
        for line in text.splitlines():
            m = DEF_RE.match(line)
            if m:
                name = m.group(1)
                break
            m = EXTERN_RE.match(line)
            if m:
                externs.setdefault(m.group(2), (m.group(1), m.group(3)))
        if name is None or name in defined:
            continue
        defined[name] = int(name[5:], 16)
        with open(os.path.join(OUT, name + '.c'), 'w') as fh:
            fh.write(transform(text))

    # Also lift any byte-matched functions from config/functions.json + missing Thumb callees
    # (batch_equiv.py skips functions already matched in config/functions.json).
    cfg = json.load(open(os.path.join(ROOT, 'config', 'compiler.json')))
    funcs_cfg = json.load(open(os.path.join(ROOT, 'config', 'functions.json')))['functions']
    rom_path = os.path.join(ROOT, cfg.get('rom', 'baserom.gba'))
    base = int(cfg.get('base', '0x08000000'), 0)
    if os.path.exists(rom_path):
        rom = open(rom_path, 'rb').read()
        lifter = lift_cfg.ControlFlowLifter(
            rom, base,
            wide_callees={int(a, 0): tuple(r) for a, r in cfg.get('thumb_wide_callees', {}).items()},
            indirect_thunks={int(a, 0): r for a, r in cfg.get('thumb_indirect_thunks', {}).items()},
            max_size=16384,
            stack_args={int(a, 0): n for a, n in cfg.get('thumb_stack_args', {}).items()},
            stack_call_widths={int(a, 0): tuple(w) for a, w in cfg.get('thumb_stack_call_widths', {}).items()},
            void_callees={int(a, 0) for a in cfg.get('thumb_void_callees', [])},
            infer_thunk_arity=True,
            noreturn_funcs={int(a, 0) for a in cfg.get('thumb_noreturn', [])},
            uninit_zero={int(a, 0): regs for a, regs in cfg.get('thumb_uninit_zero', {}).items()},
            preserve_ip_sites={int(a, 0) for a in cfg.get('thumb_preserve_ip_sites', [])},
            long_branches={int(a, 0): [int(t, 0) for t in ts] for a, ts in cfg.get('thumb_long_branches', {}).items()},
        )
        queue = ([int(f['addr'], 0) for f in funcs_cfg]
                 + [int(a, 0) for a in cfg.get('thumb_extra_entries', [])]
                 + [int(n[5:], 16) for n in externs])
        seen = set()
        while queue:
            a = queue.pop()
            if a in seen or ('func_%08X' % a) in defined:
                continue
            seen.add(a)
            if not (base <= a < base + len(rom)):
                continue
            try:
                lifted = lifter.lift(a)
            except Unsupported:
                continue
            name = 'func_%08X' % a
            c_text = lifted['c'].replace(' func(', ' %s(' % name, 1)
            for line in c_text.splitlines():
                m = EXTERN_RE.match(line)
                if m:
                    externs.setdefault(m.group(2), (m.group(1), m.group(3)))
                    ca = int(m.group(2)[5:], 16)
                    if ca not in seen:
                        queue.append(ca)
            defined[name] = a
            with open(os.path.join(OUT, name + '.c'), 'w') as fh:
                fh.write(transform(c_text))

    # Native stubs for any remaining unlifted symbols (e.g., GAX IWRAM templates).
    missing = sorted(set(externs) - set(defined))
    with open(os.path.join(OUT, 'port_stubs.c'), 'w') as fh:
        fh.write('#include "port_game.h"\n\n')
        for name in missing:
            ret, params = externs[name]
            plist = [p.strip() for p in params.split(',')]
            args = ', '.join('%s a%d' % (p, i) for i, p in enumerate(plist))
            call = ', '.join('a%d' % i for i in range(min(4, len(plist))))
            call += ', 0u' * (4 - min(4, len(plist)))
            body = 'gba_missing(0x%08Xu, %s)' % (int(name[5:], 16), call.lstrip(', '))
            if ret == 'void':
                fh.write('%s %s(%s) { (void)%s; }\n' % (ret, name, args, body))
            else:
                fh.write('%s %s(%s) { return (%s)%s; }\n' % (ret, name, args, ret, body))

    # Address -> native function table for indirect calls (vtables, callbacks, IRQs).
    with open(os.path.join(OUT, 'port_dispatch.c'), 'w') as fh:
        fh.write('#include "port_game.h"\n\n')
        for name in sorted(defined, key=defined.get):
            fh.write('extern void %s(void);\n' % name)
        fh.write('\nconst GbaDispatchEntry g_dispatch_table[] = {\n')
        for name in sorted(defined, key=defined.get):
            fh.write('    {0x%08Xu, (void (*)(void))%s},\n' % (defined[name], name))
        fh.write('};\nconst unsigned int g_dispatch_count = %d;\n' % len(defined))

    print('generated %d native functions, %d stubs for unlifted code' % (len(defined), len(missing)))


if __name__ == '__main__':
    sys.exit(main())
