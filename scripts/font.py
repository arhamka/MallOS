"""Regenerate Ubuntu Sans derivative MallUI. Normal builds use the checked-in masks."""
import ctypes as c
import hashlib
from pathlib import Path
import subprocess

source = Path(subprocess.check_output(["fc-match", "-f", "%{file}", "Ubuntu Sans"], text=True))
assert hashlib.sha256(source.read_bytes()).hexdigest() == "37e90bba45a2a1172d9f6078e45daebaa1b4e537943205cc1309f142a254fe40"
lib = c.CDLL("libcairo.so.2")
ptr, integer, real = c.c_void_p, c.c_int, c.c_double


def api(name, result, *types):
    function = getattr(lib, "cairo_" + name)
    function.restype = result
    function.argtypes = types
    return function


# Fixed cells per face, cropped to actual ink in the guest. One advance byte.
atlas = bytearray()
for size, weight, cell in [(15, 450, 20), (17, 400, 24), (17, 650, 24),
                           (30, 700, 40), (16, 550, 24), (25, 600, 32)]:
    for char in range(32, 127):
        mask = c.create_string_buffer(cell * cell)
        surface = api("image_surface_create_for_data", ptr, ptr, integer, integer,
                      integer, integer)(mask, 2, cell, cell, cell)
        ctx = api("create", ptr, ptr)(surface)
        api("select_font_face", None, ptr, c.c_char_p, integer, integer)(ctx, b"Ubuntu Sans", 0, 0)
        options = api("font_options_create", ptr)()
        api("font_options_set_variations", None, ptr, c.c_char_p)(options, f"wght={weight}".encode())
        api("set_font_options", None, ptr, ptr)(ctx, options)
        api("font_options_destroy", None, ptr)(options)
        api("set_font_size", None, ptr, real)(ctx, size)
        extents = (real * 6)()
        api("text_extents", None, ptr, c.c_char_p, ptr)(ctx, bytes([char]), extents)
        api("move_to", None, ptr, real, real)(ctx, 1, size)
        api("show_text", None, ptr, c.c_char_p)(ctx, bytes([char]))
        api("surface_flush", None, ptr)(surface)
        assert not api("status", integer, ptr)(ctx)
        advance = round(extents[4])
        assert 0 < advance < cell
        atlas.append(advance)
        atlas.extend(mask.raw)
        api("destroy", None, ptr)(ctx)
        api("surface_destroy", None, ptr)(surface)
Path("assets/atlas").write_bytes(atlas)
