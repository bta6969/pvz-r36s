import struct, os

raw = bytearray(open('main.pak','rb').read())
for i in range(len(raw)):
    raw[i] ^= 0xF7
pos = 0
magic = struct.unpack_from('<I', raw, pos)[0]; pos+=4
ver = struct.unpack_from('<I', raw, pos)[0]; pos+=4
entries = {}
while True:
    if pos >= len(raw): break
    flags = raw[pos]; pos+=1
    if flags & 0x80: break
    nw = raw[pos]; pos+=1
    if pos+nw > len(raw): break
    name = bytes(raw[pos:pos+nw]).decode('latin1'); pos+=nw
    src = struct.unpack_from('<i', raw, pos)[0]; pos+=4
    ft = struct.unpack_from('<q', raw, pos)[0]; pos+=8
    entries[name] = src

data_start = pos
print(f"Total entries in pak: {len(entries)}")
print(f"Data starts at offset: {data_start}")

extracted = 0
for name, size in entries.items():
    if name.startswith('images') or name.startswith('properties') or name.startswith('reanim') or name.startswith('particles') or name.startswith('sounds') or name.startswith('data'):
        content = bytes(raw[data_start:data_start+size])
        out_name = name.replace('\\', '/')
        out_path = './' + out_name
        os.makedirs(os.path.dirname(out_path), exist_ok=True)
        with open(out_path, 'wb') as f:
            f.write(content)
        extracted += 1
        if extracted % 500 == 0:
            print(f"Extracted {extracted} files...")
    data_start += size

print(f'Done extracting {extracted} assets from pak')