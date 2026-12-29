"""Draw icon.ico from the two SVG files. Run it after changing either one.

Needs only Python and Microsoft Edge: python apps/desktop/icon/make_icon.py
"""
import os, pathlib, struct, subprocess, tempfile

HERE = pathlib.Path(__file__).resolve().parent
EDGE = pathlib.Path(os.environ["ProgramFiles(x86)"], "Microsoft/Edge/Application/msedge.exe")
SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]


def draw(size, folder):
    """One size as PNG. Small ones use the simpler drawing."""
    svg = (HERE / ("icon-small.svg" if size <= 24 else "icon.svg")).read_text("utf-8")
    page = folder / f"{size}.html"
    page.write_text(
        f"<style>body{{margin:0}}svg{{display:block;width:{size}px;height:{size}px}}</style>{svg}", "utf-8")
    out = folder / f"{size}.png"
    # Edge has a minimum window size, so the picture is cut from the corner of a larger one.
    subprocess.run([
        str(EDGE), "--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
        "--default-background-color=00000000", f"--user-data-dir={folder / 'profile'}",
        "--window-size=600,600", f"--screenshot={out}", page.as_uri(),
    ], check=True, capture_output=True, timeout=60)
    return crop(out.read_bytes(), size)


def crop(png, size):
    """The top left corner of an 8-bit RGBA PNG."""
    import zlib
    at, data = 8, b""
    while at < len(png):
        length, kind = struct.unpack(">I4s", png[at:at + 8])
        body = png[at + 8:at + 8 + length]
        if kind == b"IHDR":
            width, height, depth, color = struct.unpack(">IIBB", body[:10])
            assert (depth, color) == (8, 6), "expected an RGBA screenshot"
        if kind == b"IDAT":
            data += body
        at += length + 12
    raw, stride = zlib.decompress(data), width * 4
    above, rows = bytearray(stride), []
    for y in range(size):
        start = y * (stride + 1)
        mode, row = raw[start], bytearray(raw[start + 1:start + 1 + stride])
        for i in range(stride):
            a = row[i - 4] if i >= 4 else 0
            b = above[i]
            c = above[i - 4] if i >= 4 else 0
            p = a + b - c
            near = min((abs(p - a), 0, a), (abs(p - b), 1, b), (abs(p - c), 2, c))[2]
            row[i] = (row[i] + (0, a, b, (a + b) // 2, near)[mode]) & 255
        rows.append(b"\0" + bytes(row[:size * 4]))
        above = row

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    head = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head) + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b"")


with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as name:
    images = [draw(size, pathlib.Path(name)) for size in SIZES]
at = 6 + 16 * len(images)
entries = b""
for size, image in zip(SIZES, images):
    entries += struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(image), at)
    at += len(image)
(HERE / "icon.ico").write_bytes(struct.pack("<HHH", 0, 1, len(images)) + entries + b"".join(images))
print("wrote icon.ico with sizes", *SIZES)
