
import os
import sys
import struct

def wrap_fbasic_bin(raw_data, load_addr=0x6000, exec_addr=0x6000):
    """生バイナリに F-BASIC LOADM 用 5バイトヘッダ・フッタを付与する"""
    if len(raw_data) >= 10 and raw_data[0] == 0x00 and raw_data[-5] == 0xFF:
        return raw_data
    length = len(raw_data)
    header = struct.pack('>BHH', 0x00, length, load_addr)
    footer = struct.pack('>BHH', 0xFF, 0x0000, exec_addr)
    return header + raw_data + footer

def create_fm7_d77_official(bin_path, d77_path, fm7_filename="TESTPROG", bas_path=None, load_addr=0x6000):
    with open(bin_path, 'rb') as f:
        raw_bin = f.read()

    bin_data = wrap_fbasic_bin(raw_bin, load_addr, load_addr)

    bas_data = None
    bas_disk_name = "TEST.BAS"
    if bas_path and os.path.exists(bas_path):
        with open(bas_path, 'r', encoding='ascii', errors='replace') as f:
            raw_text = f.read()
        lines = raw_text.replace('\r\n', '\n').replace('\r', '\n').split('\n')
        lines = [line for line in lines if line.strip() != '']
        bas_data = ('\r\n' + '\r\n'.join(lines) + '\r\n\x1a').encode('ascii')
        bas_disk_name = os.path.basename(bas_path).upper()[:8]

    NUM_CYLS = 40
    NUM_SIDES = 2
    NUM_TRACKS = NUM_CYLS * NUM_SIDES
    SECTORS_PER_TRACK = 16
    SECTOR_SIZE = 256
    SECTOR_HEADER_SIZE = 16
    TRACK_BYTES = SECTORS_PER_TRACK * (SECTOR_HEADER_SIZE + SECTOR_SIZE)
    D77_HEADER_SIZE = 0x2B0
    CLUSTER_SIZE = 8 * SECTOR_SIZE

    sectors = {}
    for c in range(NUM_CYLS):
        for h in range(NUM_SIDES):
            for r in range(1, SECTORS_PER_TRACK + 1):
                sectors[(c, h, r)] = bytearray(b'\x00' * SECTOR_SIZE)

    id_sec = sectors.get((0, 0, 3))
    id_sec[0:5] = bytes([0x53, 0x59, 0x53, 0x02, 0x02])

    fat_sec = sectors.get((1, 0, 1))
    fat_sec[0:5] = bytes([0x00, 0x00, 0xFF, 0xFF, 0xFF])
    fat_sec[5:157] = b'\xff' * 152

    for r in range(4, 17):
        sectors.get((1, 0, r))[0:256] = b'\xff' * 256
    for r in range(1, 17):
        sectors.get((1, 1, r))[0:256] = b'\xff' * 256

    dir_sec = sectors.get((1, 0, 4))

    def write_file(data_bytes, name_8char, file_type, ascii_flag, start_clus, dir_slot):
        n_clus = (len(data_bytes) + CLUSTER_SIZE - 1) // CLUSTER_SIZE
        if n_clus == 0:
            n_clus = 1

        for c in range(n_clus):
            curr_c = start_clus + c
            if c < n_clus - 1:
                fat_val = curr_c + 1
            else:
                rem = len(data_bytes) - (c * CLUSTER_SIZE)
                used_sec = (rem + SECTOR_SIZE - 1) // SECTOR_SIZE
                if used_sec == 0:
                    used_sec = 1
                fat_val = 0xC0 + (used_sec - 1)

            fat_sec[5 + curr_c : 6 + curr_c] = bytes([fat_val])

            cyl = 2 + (curr_c // 4)
            side = (curr_c % 4) // 2
            base_sec = ((curr_c % 2) * 8) + 1

            for s in range(8):
                off = (c * CLUSTER_SIZE) + (s * SECTOR_SIZE)
                t_sec = sectors.get((cyl, side, base_sec + s))
                if off < len(data_bytes):
                    chunk = data_bytes[off : off + SECTOR_SIZE]
                    pad_byte = b'\x1a' if ascii_flag == 0xFF else b'\x00'
                    t_sec[0:256] = pad_byte * 256
                    t_sec[0:len(chunk)] = chunk

        base = dir_slot * 32
        dir_sec[base : base + 8] = name_8char.upper().ljust(8)[:8].encode('ascii')
        dir_sec[base + 8 : base + 11] = b'\x00\x00\x00'
        dir_sec[base + 11 : base + 16] = bytes([file_type, ascii_flag, 0x00, start_clus, 0x00])
        dir_sec[base + 16 : base + 32] = b'\x00' * 16

        return start_clus + n_clus

    next_clus = write_file(bin_data, fm7_filename, 0x02, 0x00, 0, 0)
    included = [fm7_filename.upper()]

    if bas_data is not None:
        write_file(bas_data, bas_disk_name, 0x00, 0xFF, next_clus, 1)
        included.append(bas_disk_name)

    disk_size = D77_HEADER_SIZE + (NUM_TRACKS * TRACK_BYTES)
    d77 = bytearray(disk_size)

    d77[0:16] = b'FM7_C_DEV       '
    d77[0x1A:0x1C] = b'\x00\x00'
    struct.pack_into('<I', d77, 0x1C, disk_size)

    curr_offset = D77_HEADER_SIZE
    for trk in range(NUM_TRACKS):
        struct.pack_into('<I', d77, 0x20 + (trk * 4), curr_offset)
        cyl = trk // 2
        side = trk % 2
        for r in range(1, SECTORS_PER_TRACK + 1):
            sec_hdr = bytearray(SECTOR_HEADER_SIZE)
            sec_hdr[0:4] = bytes([cyl, side, r, 0x01])
            struct.pack_into('<H', sec_hdr, 4, SECTORS_PER_TRACK)
            sec_hdr[6:9] = b'\x00\x00\x00'
            struct.pack_into('<H', sec_hdr, 14, SECTOR_SIZE)

            d77[curr_offset : curr_offset + SECTOR_HEADER_SIZE] = sec_hdr
            curr_offset += SECTOR_HEADER_SIZE
            d77[curr_offset : curr_offset + SECTOR_SIZE] = sectors.get((cyl, side, r))
            curr_offset += SECTOR_SIZE

    with open(d77_path, 'wb') as f:
        f.write(d77)

    print(f"Success: {d77_path} created (Official FM-7 2D format | contains {', '.join(included)})")

if __name__ == '__main__':
    it = iter(sys.argv[1:])
    in_b = next(it, None)
    out_d = next(it, None)
    if not in_b or not out_d:
        print("Usage: python3 make_d77.py <in.bin> <out.d77> [FM7_NAME] [in.bas] [load_addr_hex]")
        sys.exit(1)
    fname = next(it, "TESTPROG")
    bfile = next(it, None)
    laddr = int(next(it, "0x6000"), 16)
    create_fm7_d77_official(in_b, out_d, fname, bfile, laddr)
