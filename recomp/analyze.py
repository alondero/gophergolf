"""Analyse the PEF image: relocate data, identify import glue stubs,
transition vectors, functions and switch tables."""
import struct

import layout
from ppc import decode_section, decode
from pef import PEF


class Analysis:
    def __init__(self, pef: PEF):
        self.pef = pef
        self.code = pef.section_bytes(0)
        self.data = bytearray(pef.section_bytes(1))
        ptrs, imports = pef.decode_relocations(
            pef.loader_data[pef.reloc_instr_offset:pef.loader_strings_offset])
        self.import_names = [s["name"] for s in pef.symbols]
        self.import_libraries = [s["library"] for s in pef.symbols]
        self.code_reloc_offsets = set()
        self.data_reloc_offsets = set()
        for off, sec in ptrs:
            val = struct.unpack(">I", self.data[off:off + 4])[0]
            if sec == 0:
                val += layout.CODE_BASE
                self.code_reloc_offsets.add(off)
            else:
                val += layout.DATA_BASE
                self.data_reloc_offsets.add(off)
            self.data[off:off + 4] = struct.pack(">I", val)
        for off, sym in imports:
            val = struct.unpack(">I", self.data[off:off + 4])[0] + layout.IMP_BASE + sym * 8
            self.data[off:off + 4] = struct.pack(">I", val)
        self.raw_code = self.code
        self.data = bytes(self.data)
        self._find_glue_stubs()
        self._find_tvectors()
        self._find_functions()
        self._analyse_switches()

    def _find_glue_stubs(self):
        """Find generated glue stubs that load a TOC slot and jump to an import's TVector."""
        code = self.code
        slot_to_import = {}
        for i in range(len(self.import_names)):
            slot_to_import[layout.DATA_BASE + i * 4] = i
        self.glue = {}          # code offset -> import index
        self.stub_offsets = set()
        # regular 6-instruction stubs:
        # lwz r12,disp(r2); stw r2,20(r1); lwz r0,0(r12); lwz r2,4(r12); mtctr r0; bctr
        pat_stw = bytes.fromhex("90410014")
        pat_lwz0 = bytes.fromhex("800c0000")
        pat_lwz2 = bytes.fromhex("804c0004")
        pat_mtctr = bytes.fromhex("7c0903a6")
        pat_bctr = bytes.fromhex("4e800420")
        toc = layout.DATA_BASE + layout.DATA_TOC_OFFSET
        for off in range(0, len(code) - 24, 4):
            w0 = struct.unpack(">I", code[off:off + 4])[0]
            if (w0 & 0xFFFF0000) != 0x81820000:
                continue
            if (code[off + 4:off + 8] != pat_stw or code[off + 8:off + 12] != pat_lwz0 or
                    code[off + 12:off + 16] != pat_lwz2 or code[off + 16:off + 20] != pat_mtctr or
                    code[off + 20:off + 24] != pat_bctr):
                continue
            disp = struct.unpack(">h", code[off + 2:off + 4])[0]
            slot = (toc + disp) & 0xFFFFFFFF
            if slot in slot_to_import:
                self.glue[off] = slot_to_import[slot]
                self.stub_offsets.add(off)
        # generic TVector call stub:
        # lwz r0,0(r12); stw r2,20(r1); mtctr r0; lwz r2,4(r12); bctr
        pat_generic = bytes.fromhex("800c0000904100147c0903a6804c00044e800420")
        self.tvector_stub = None
        for off in range(0, len(code) - 20, 4):
            if code[off:off + 20] == pat_generic:
                self.tvector_stub = off
                self.stub_offsets.add(off)
                break
        if self.tvector_stub is None:
            raise ValueError("generic TVector call stub not found")
        self.code_end = min(self.stub_offsets)

    def _find_tvectors(self):
        """Find transition vectors: (code address, TOC pointer) pairs in data."""
        self.tvectors = {}
        data = self.data
        for off in self.code_reloc_offsets:
            if off + 8 > len(data):
                continue
            code_addr, toc = struct.unpack(">II", data[off:off + 8])
            if (layout.CODE_BASE <= code_addr < layout.CODE_BASE + self.code_end and
                    toc == layout.DATA_BASE + layout.DATA_TOC_OFFSET):
                self.tvectors[off] = code_addr - layout.CODE_BASE
        main_tv_off = self.pef.main_offset
        main_code, main_toc = struct.unpack(">II", data[main_tv_off:main_tv_off + 8])
        self.main_toc = main_toc
        self.main_code = main_code - layout.CODE_BASE

    def _find_functions(self):
        insns = decode_section(self.code, 0, self.code_end)
        self.insns = {i.addr: i for i in insns}
        entries = {self.main_code}
        for v in self.tvectors.values():
            entries.add(v)
        for i in insns:
            if i.op == "b" and i.lk == 1 and i.aa == 0:
                target = i.addr + i.li
                if target not in self.glue and target != self.tvector_stub:
                    entries.add(target)
        entries = sorted(e for e in entries if 0 <= e < self.code_end)
        # Verify functions form a contiguous partition of the code section.
        self.functions = []
        for idx, entry in enumerate(entries):
            end = entries[idx + 1] if idx + 1 < len(entries) else self.code_end
            self.functions.append({
                "entry": entry, "end": end,
                "insns": [self.insns[a] for a in range(entry, end, 4)],
            })
        if entries[0] != 0:
            raise ValueError(f"first function entry is {entries[0]:06x}, expected 0")
        self.entry_set = set(entries)

    def _analyse_switches(self):
        """Resolve each mtctr/lwzx/bctr switch jump by scanning the table it loads."""
        self.switches = {}
        data = self.data
        for func in self.functions:
            insns = func["insns"]
            for k, ins in enumerate(insns):
                if ins.op != "bcctr":
                    continue
                # Find the nearest preceding addi rX, r2, imm (the table base)
                table_off = None
                bound = None
                for back in range(k - 1, max(-1, k - 10), -1):
                    j = insns[back]
                    if j.op == "addi" and j.ra == 2:
                        table_off = layout.DATA_TOC_OFFSET + j.simm
                        break
                for back in range(k - 1, max(-1, k - 24), -1):
                    j = insns[back]
                    if j.op == "cmplwi":
                        bound = j.uimm
                        break
                if table_off is None or bound is None:
                    raise ValueError(f"cannot resolve switch at {ins.addr:06x}")
                targets = []
                for idx in range(bound + 1):
                    o = table_off + idx * 4
                    if o not in self.code_reloc_offsets:
                        raise ValueError(f"switch table entry at {o:06x} is not a code pointer")
                    v = struct.unpack(">I", data[o:o + 4])[0] - layout.CODE_BASE
                    if not (func["entry"] <= v < func["end"]):
                        raise ValueError(f"switch target {v:06x} outside function at {ins.addr:06x}")
                    targets.append(v)
                self.switches[ins.addr] = targets

    def labels_for(self, func):
        labels = set()
        lo, hi = func["entry"], func["end"]
        for ins in func["insns"]:
            if ins.op == "b" and ins.lk == 0:
                labels.add(ins.addr + ins.li)
            elif ins.op in ("bc", "bclr", "bcctr"):
                if ins.op == "bc":
                    t = ins.addr + ins.bd
                    if lo <= t < hi:
                        labels.add(t)
                elif ins.op == "bcctr" and ins.addr in self.switches:
                    labels.update(self.switches[ins.addr])
        return labels
