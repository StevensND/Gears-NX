"""gears-nx (2026-11-22): a reader for uncompressed UE3 packages (.upk / .u) of Gears of War's PC release (file
version 497, licensee 13), as a reference for the Xbox 360 menus. It reads the header, the name, import and export
tables and an export's tagged properties. Read-only: it never writes a package.

Usage:
  py tools/ue3_package.py header PACKAGE
  py tools/ue3_package.py tree PACKAGE OBJECTNAME          the export named OBJECTNAME and everything inside it
  py tools/ue3_package.py props PACKAGE PATH              an export's tagged properties (PATH: Outer.Outer.Name)
  py tools/ue3_package.py class PACKAGE CLASSNAME          a script class's fields, in order (from a .u)
"""
import struct
import sys


class Package:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        self.pos = 0
        tag, self.version, self.licensee = struct.unpack_from('<IHH', self.data, 0)
        if tag != 0x9E2A83C1:
            sys.exit('not a little-endian UE3 package')
        self.pos = 8
        self.header_size = self.i32()
        self.folder = self.fstring()
        self.flags = self.u32()
        self.name_count, self.name_offset = self.i32(), self.i32()
        self.export_count, self.export_offset = self.i32(), self.i32()
        self.import_count, self.import_offset = self.i32(), self.i32()
        self.names = []
        self.pos = self.name_offset
        for _ in range(self.name_count):
            self.names.append(self.fstring())
            self.pos += 8  # flags
        self.imports = []
        self.pos = self.import_offset
        for _ in range(self.import_count):
            class_package, class_name = self.fname(), self.fname()
            self.pos += 8  # licensee 13: 8 more bytes (a third name, usually the class's)
            outer, name = self.i32(), self.fname()
            self.imports.append({'class_package': class_package, 'class': class_name, 'outer': outer, 'name': name})
        self.exports = []
        self.pos = self.export_offset
        for _ in range(self.export_count):
            e = {'class': self.i32(), 'super': self.i32(), 'outer': self.i32(), 'name': self.fname(),
                 'archetype': self.i32()}
            e['flags'] = self.u64()
            e['size'], e['offset'] = self.i32(), self.i32()
            component_count = self.i32()  # ComponentMap (version < 543): {FName, index} pairs
            self.pos += component_count * 12
            e['export_flags'] = self.u32()
            net_count = self.i32()
            self.pos += net_count * 4 + 16 + 4  # the net object counts, the package GUID, the package flags
            self.exports.append(e)

    # Primitive reads.
    def i32(self):
        v = struct.unpack_from('<i', self.data, self.pos)[0]
        self.pos += 4
        return v

    def u32(self):
        v = struct.unpack_from('<I', self.data, self.pos)[0]
        self.pos += 4
        return v

    def u64(self):
        v = struct.unpack_from('<Q', self.data, self.pos)[0]
        self.pos += 8
        return v

    def f32(self):
        v = struct.unpack_from('<f', self.data, self.pos)[0]
        self.pos += 4
        return v

    def fstring(self):
        n = self.i32()
        if n == 0:
            return ''
        if n > 0:
            s = self.data[self.pos:self.pos + n - 1].decode('latin-1')
            self.pos += n
        else:
            s = self.data[self.pos:self.pos - 2 * n - 2].decode('utf-16-le')
            self.pos += -2 * n
        return s

    def fname(self):
        index, number = self.i32(), self.i32()
        if not 0 <= index < len(self.names):
            return f'?name{index}'
        return self.names[index] + (f'_{number - 1}' if number else '')

    # Object references: > 0 an export (index + 1), < 0 an import (-index - 1), 0 none.
    def ref_name(self, ref):
        if ref > 0:
            return self.exports[ref - 1]['name']
        if ref < 0:
            return self.imports[-ref - 1]['name']
        return 'None'

    def path(self, ref):
        parts = []
        while ref:
            parts.append(self.ref_name(ref))
            ref = self.exports[ref - 1]['outer'] if ref > 0 else self.imports[-ref - 1]['outer']
        return '.'.join(reversed(parts))

    def class_name(self, export):
        return self.ref_name(export['class']) if export['class'] else 'Class'

    def find(self, path):
        for i, e in enumerate(self.exports):
            if self.path(i + 1) == path or e['name'] == path:
                return i + 1
        return 0

    # Tagged properties, as UObject::Serialize writes them (after the net index).
    def properties(self, ref, depth=0, end=None):
        e = self.exports[ref - 1]
        if end is None:
            self.pos = e['offset']
            end = e['offset'] + e['size']
            self.i32()  # net index
        out = []
        while self.pos < end:
            name = self.fname()
            if name == 'None':
                break
            ptype, size, array_index = self.fname(), self.i32(), self.i32()
            label = name + (f'[{array_index}]' if array_index else '')
            if ptype == 'BoolProperty':
                out.append((depth, label, ptype, bool(self.u32())))
                continue
            struct_name = self.fname() if ptype == 'StructProperty' else None
            start = self.pos
            value = self.value(ptype, size, struct_name, depth)
            self.pos = start + size
            out.append((depth, label, ptype + (f'<{struct_name}>' if struct_name else ''), value))
            if isinstance(value, list):
                out.extend(value)
                out[-len(value) - 1] = (depth, label, out[-len(value) - 1][2], f'({len(value)} lines)')
        return out

    def value(self, ptype, size, struct_name, depth):
        if ptype == 'IntProperty':
            return self.i32()
        if ptype == 'FloatProperty':
            return round(self.f32(), 4)
        if ptype == 'NameProperty':
            return self.fname()
        if ptype in ('ObjectProperty', 'ComponentProperty', 'ClassProperty'):
            return self.path(self.i32())
        if ptype == 'ByteProperty':
            return self.data[self.pos] if size == 1 else self.fname()
        if ptype == 'StrProperty':
            return repr(self.fstring())
        if ptype == 'ArrayProperty':
            count = self.i32()
            rest = size - 4
            if count and rest == count * 4:
                return ', '.join(self.path(struct.unpack_from('<i', self.data, self.pos + 4 * k)[0]) for k in range(count))
            # An array of tagged structs: each element's properties, then None.
            end, elements = self.pos + rest, []
            try:
                for k in range(count):
                    elements.append((depth + 1, f'[{k}]', 'element', ''))
                    elements.extend(self.properties(0, depth + 2, end))
                return elements
            except (struct.error, IndexError, UnicodeDecodeError):
                return f'array of {count}, {rest} bytes'
        if ptype == 'StructProperty':
            known = {'Vector': '<3f', 'Vector2D': '<2f', 'Color': '<4B', 'LinearColor': '<4f', 'Rotator': '<3i'}
            if struct_name in known:
                return struct.unpack_from(known[struct_name], self.data, self.pos)
            # A tagged struct: its own properties, then None.
            nested = self.properties(0, depth + 1, self.pos + size) if size >= 8 else []
            return nested
        return self.data[self.pos:self.pos + min(size, 24)].hex()


def main():
    cmd, path = sys.argv[1], sys.argv[2]
    p = Package(path)
    if cmd == 'header':
        print(f'version {p.version}, licensee {p.licensee}, flags {p.flags:08X}, names {p.name_count}, '
              f'exports {p.export_count}, imports {p.import_count}')
        for i, e in enumerate(p.exports[:15]):
            print(f'  export {i + 1}: {p.path(i + 1)} ({p.class_name(e)}), {e["size"]} bytes at {e["offset"]}')
    elif cmd == 'tree':
        root = p.find(sys.argv[3])
        if not root:
            sys.exit('not found')
        prefix = p.path(root)
        for i, e in enumerate(p.exports):
            full = p.path(i + 1)
            if full == prefix or full.startswith(prefix + '.'):
                print(f'{full[len(prefix) - len(p.ref_name(root)):]} ({p.class_name(e)}), {e["size"]} bytes'
                      f', archetype {p.path(e["archetype"])}')
    elif cmd == 'props':
        ref = p.find(sys.argv[3])
        if not ref:
            sys.exit('not found')
        print(f'{p.path(ref)} ({p.class_name(p.exports[ref - 1])}), archetype {p.path(p.exports[ref - 1]["archetype"])}')
        for depth, label, ptype, value in p.properties(ref):
            print(f'{"  " * (depth + 1)}{label} ({ptype}) = {value}')
    elif cmd == 'class':
        cls = p.find(sys.argv[3])
        if not cls:
            sys.exit('not found')
        for i, e in enumerate(p.exports):
            if e['outer'] == cls and p.class_name(e).endswith(('Property', 'Function', 'Enum', 'Struct', 'Const',
                                                               'State', 'ScriptStruct')):
                print(f'  {e["name"]} ({p.class_name(e)})')
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
