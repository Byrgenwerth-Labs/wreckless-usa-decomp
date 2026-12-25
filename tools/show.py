"""What is known about a function or a source file, to start writing it.

  show.py NAME         prototype, locals with their stack slots, and the original instructions with names
  show.py XG4/CODE/MAIN/src/camera.c  that file's variables and functions, in the original order

The listing shows where each line of the original source starts. The step of a for loop has the line of its head again.
A line in brackets left no code: only a brace, a declaration, or a statement without effect. "{" and "}" enclose the code of
a block that the compiler marked. It marks a block without variables of its own when something was declared in it all the
same: by a call without a prototype, or by `extern`. The function's own block is marked too when all its variables are in
nested blocks. A nested block with variables isn't marked: its lines in brackets show it, the first and the last one.

Registers have the names that match uses: $8 to $11 are a4 to a7. Behind a load of a constant stands its value, behind the address of a text the
text, and a variable that lives in a register has the register's name."""
import bisect
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compare
import stabs


GPR = "zero at v0 v1 a0 a1 a2 a3 a4 a5 a6 a7 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split()
# The EE's own instructions, which capstone doesn't know: the MMI group by its function, and by the shift field where that has a group of its own
MMI = {0: "madd", 1: "maddu", 4: "plzcw", 24: "mult1", 25: "multu1", 26: "div1", 27: "divu1", 32: "madd1", 33: "maddu1"}
MMI_MOVE = {16: "mfhi1", 17: "mthi1", 18: "mflo1", 19: "mtlo1"}
MMI_GROUP = {
    (8, 0): "paddw", (8, 1): "psubw", (8, 2): "pcgtw", (8, 3): "pmaxw", (8, 4): "paddh", (8, 5): "psubh", (8, 18): "pextlw", (8, 19): "ppacw",
    (8, 22): "pextlh", (8, 23): "ppach", (8, 26): "pextlb", (8, 27): "ppacb",
    (40, 1): "pabsw", (40, 2): "pceqw", (40, 3): "pminw", (40, 16): "padduw", (40, 18): "pextuw", (40, 22): "pextuh", (40, 26): "pextub",
    (9, 14): "pcpyld", (9, 18): "pand", (9, 19): "pxor", (9, 26): "pexeh", (9, 27): "prevh", (9, 30): "pexew", (9, 31): "prot3w",
    (41, 14): "pcpyud", (41, 18): "por", (41, 19): "pnor", (41, 26): "pexch", (41, 27): "pcpyh", (41, 30): "pexcw"}
VU_OPS = {0: "vadd", 1: "vsub", 2: "vmadd", 3: "vmsub", 4: "vmax", 5: "vmini", 6: "vmul"}               # with one field of ft: x, y, z, w
VU_FULL = {28: "vmulq", 29: "vmaxi", 30: "vmuli", 31: "vminii", 32: "vaddq", 33: "vmaddq", 34: "vaddi", 35: "vmaddi", 36: "vsubq", 37: "vmsubq",
           38: "vsubi", 39: "vmsubi", 40: "vadd", 41: "vmadd", 42: "vmul", 43: "vmax", 44: "vsub", 45: "vmsub", 46: "vopmsub", 47: "vmini"}
VU_ACC = {0: "vadda", 1: "vsuba", 2: "vmadda", 3: "vmsuba", 6: "vmula"}


def own_instruction(w):
    """The text of an instruction that only the EE has, or None"""
    op, rs, rt, rd, sa, fn = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w >> 6 & 31, w & 63
    g = [f"${n}" for n in GPR]
    if op == 0 and fn in (24, 25):                                                 # mult with a third register
        return f"mult{'u' * (fn == 25)} {g[rd]}, {g[rs]}, {g[rt]}"
    if op == 28 and fn in MMI:
        return f"{MMI[fn]} {'' if fn in (26, 27) else g[rd] + ', '}{g[rs]}" + ("" if fn == 4 else f", {g[rt]}")
    if op == 28 and fn in MMI_MOVE:
        return f"{MMI_MOVE[fn]} {g[rs] if fn & 1 else g[rd]}"
    if op == 28 and (fn, sa) in MMI_GROUP:
        name = MMI_GROUP[fn, sa]
        return f"move128 {g[rd]}, {g[rs]}" if name == "por" and not rt else f"{name} {g[rd]}, {g[rs]}, {g[rt]}"
    if op == 16:
        return {0x38: "ei", 0x39: "di"}.get(fn) if rs == 16 else f"{'mtc0' if rs == 4 else 'mfc0'} {g[rt]}, ${rd}"
    if op == 17 and rs == 16 and fn in (4, 22, 24, 25, 26, 28, 29, 30, 31, 40, 41):
        d, s, t = f"$f{sa}", f"$f{rd}", f"$f{rt}"
        return {4: f"sqrt.s {d}, {t}", 22: f"rsqrt.s {d}, {s}, {t}", 24: f"adda.s {s}, {t}", 25: f"suba.s {s}, {t}", 26: f"mula.s {s}, {t}", 28: f"madd.s {d}, {s}, {t}",
                29: f"msub.s {d}, {s}, {t}", 30: f"madda.s {s}, {t}", 31: f"msuba.s {s}, {t}", 40: f"max.s {d}, {s}, {t}", 41: f"min.s {d}, {s}, {t}"}[fn]
    if op == 18 and rs < 16:
        name = {1: "qmfc2", 2: "cfc2", 5: "qmtc2", 6: "ctc2"}.get(rs)
        return name and f"{name}{'.i' if w & 1 else ''} {g[rt]}, {'vf' if rs in (1, 5) else 'vi'}{rd}"
    if op == 18:
        field = "".join(c for k, c in enumerate("xyzw") if rs & 8 >> k)
        d, s, t, one = f"vf{sa}", f"vf{rd}", f"vf{rt}", "xyzw"[fn & 3]
        if fn < 28:
            return f"{VU_OPS[fn >> 2]}{one}.{field} {d}, {s}, {t}{one}"
        if fn < 48:
            return f"{VU_FULL[fn]}.{field} {d}, {s}" + (f", {'Q' if fn in (28, 32, 33, 36, 37) else 'I'}" if fn < 40 else f", {t}") if fn in VU_FULL else None
        if fn >= 60:
            if sa < 4 or sa == 6:                                                  # vadda, vsuba, vmadda, vmsuba, vmula with one field
                return f"{VU_ACC[sa]}{one}.{field} ACC, {s}, {t}{one}"
            return vu_rest(w, field, s, t)
    return None


def vu_rest(w, field, s, t):
    """The macro instructions with a function of eleven bits"""
    fn, sa = w & 3, w >> 6 & 31
    fsf, ftf = "xyzw"[w >> 21 & 3], "xyzw"[w >> 23 & 3]
    name = {(0, 4): "vitof0", (1, 4): "vitof4", (2, 4): "vitof12", (3, 4): "vitof15", (0, 5): "vftoi0", (1, 5): "vftoi4", (2, 5): "vftoi12", (3, 5): "vftoi15",
            (1, 7): "vabs", (0, 12): "vmove", (1, 12): "vmr32"}.get((fn, sa))
    if name:
        return f"{name}.{field} {t}, {s}"
    name = {(0, 10): "vadda", (1, 10): "vmadda", (2, 10): "vmula", (0, 11): "vsuba", (1, 11): "vmsuba", (2, 11): "vopmula"}.get((fn, sa))
    if name:
        return f"{name}.{field} ACC, {s}, {t}"
    return {(0, 14): f"vdiv Q, {s}{fsf}, {t}{ftf}", (1, 14): f"vsqrt Q, {t}{ftf}", (2, 14): f"vrsqrt Q, {s}{fsf}, {t}{ftf}", (3, 14): "vwaitq", (3, 11): "vnop",
            (3, 7): f"vclipw.xyz {s}, {t}w", (0, 7): f"vmulaq.{field} ACC, {s}, Q"}.get((fn, sa))


def register(n):
    """The name of a register in the debug info: 0 to 31, and the float registers from 32 on"""
    return f"${GPR[n]}" if n < 32 else f"$f{n - 32}" if n < 64 else f"register {n}"


def inside(r, a):
    """NAME+N for an address inside one of the game's variables"""
    k = bisect.bisect_right(r.starts, a) - 1
    if k < 0 or a >= r.starts[k] + max(r.size.get(r.starts[k], 0), 1) or a - r.starts[k] > 0x100000:
        return ""
    return f"{r.at[r.starts[k]]}+0x{a - r.starts[k]:X}"


def constant(r, op, a):
    """The value of a constant in .rodata that is loaded, or the text whose address is taken"""
    sec = r.elf.sections.get(".rodata")
    if not sec or not sec[3] <= a < sec[3] + sec[5]:
        return ""
    if op == 49:
        return f"{struct.unpack('<f', r.elf.read(a, 4))[0]:.9g}f"
    if op == 55:
        return "0x%X or %.17g" % struct.unpack("<Qd", r.elf.read(a, 8) * 2)
    if op == 9:
        text = (r.elf.read(a, min(80, sec[3] + sec[5] - a)) or b"").split(b"\0")[0]
        if len(text) > 1 and all(32 <= c < 127 or c in b"\n\t\r" or c > 160 for c in text):
            return '"' + text.decode("cp1252", "replace").replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t") + '"'
    return ""


def listing(r, f, lines, blocks, variables):
    """The original instructions, with calls, small-data and lui/lo pairs named, source lines and nested blocks."""
    dis = compare.disassembler()
    base, size = int(f["address"], 16), int(f["size"])
    code = r.elf.read(base, size)
    high = {}
    for i in range(0, size, 4):
        w = int.from_bytes(code[i:i + 4], "little")
        op, rs, rt, note = w >> 26, w >> 21 & 31, w >> 16 & 31, ""
        for _lo, _hi, depth in sorted((b for b in blocks if b[1] == base + i > b[0]), key=lambda b: -b[2]):
            print("  " * depth + "    }")
        here = [n for a, n in lines if a == base + i]
        if here:
            print(f"  line {here[-1]}" + "".join(f" [{n}]" for n in here[:-1] if n != here[-1]))
        for lo, hi, depth in blocks:
            if lo == base + i:
                own = not depth and hi >= lines[-1][0] and lo <= min((a for a, _n in lines if a > base), default=lo)
                print("  " * depth + "    { " + ("(the function's own block: no variable is declared at its top)" if own and variables else
                                                 "(a call without a prototype, here or in a nested block)" if own else "(a call without a prototype)") +
                      (" }" if hi == lo else ""))
        if op in (2, 3):
            note = r.name(w << 2 & 0xFFFFFFC)
        elif op == 15:
            high[rt] = (w & 0xFFFF) << 16
        elif op >= 9 and rs == 28:
            note = r.name(r.gp + compare.sext(w))
        elif (op == 9 or op > 25) and rs in high:
            a = high[rs] + compare.sext(w)
            note = r.at.get(a, "") or inside(r, a) or constant(r, op, a)
        written = w >> 11 & 31 if op in (0, 28) else rt if 8 <= op < 15 or op in (26, 27, 30) or 32 <= op < 40 or op == 55 else None
        high.pop(written, None)                              # the register holds something else from here on
        text = own_instruction(w) or dis(w, base + i)
        text = re.sub(r"\$t([0-3])\b", lambda m: f"$a{int(m[1]) + 4}", text) if op != 28 else text
        print(f"  {base + i:06x}  {text:34s}{'; ' + note if note else ''}")
    for _lo, _hi, depth in sorted((b for b in blocks if b[1] >= base + size), key=lambda b: -b[2]):
        print("  " * depth + "    }")


def main():
    want = sys.argv[1:]
    if not want:
        print(__doc__)
        return
    r = compare.Retail()
    r.starts = sorted(r.at)
    names = {f["name"]: f for f in r.funcs}
    for arg in want:
        if arg.endswith(".c"):
            for v in compare.table("variables.csv"):
                if v["file"] == arg:
                    print(f"{v['address']}  {v['static'] + ' ' if v['static'] else ''}{v['declaration']};")
            for f in r.funcs:
                if f["file"] == arg:
                    print(f"{f['address']}  {f['size']:>6s} bytes  {f['static'] + ' ' if f['static'] else ''}{f['prototype']}")
        elif arg not in names:
            print(f"{arg}: not one of the game's functions")
    want = [a for a in want if a in names]
    if not want:
        return
    notes = stabs.source_lines(r.elf)
    for src, _folder, _adr, ty, _order, funcs, _glob in stabs.units(r.elf):
        for f in funcs:
            if f.name in want and r.by_unit.get((src, f.name)):
                info = r.by_unit[src, f.name]
                print(f"// {src}  {info['address']}  {info['size']} bytes" + (f", from {info['header']}" if info["header"] else ""))
                print(f"{'static ' if f.static else ''}{info['prototype']}")
                for n, t, o in f.params + f.locals:
                    home = ", ".join(register(v) for v in f.registers.get(n, []))
                    print(f"    {ty.decl(t, n) + ';':40s}// " + (f"debug offset {o}" if o is not None else home or "register"))
                listing(r, info, *notes.get(int(info["address"], 16), ([], [])), f.locals)


if __name__ == "__main__":
    main()
