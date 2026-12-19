"""Optional atlas regeneration with libcairo and DejaVu Sans 2.37."""
import ctypes as c
from pathlib import Path

lib = c.CDLL("libcairo.so.2")
ptr, integer, real = c.c_void_p, c.c_int, c.c_double


def api(name, result, *types):
    function = getattr(lib, "cairo_" + name)
    function.restype = result
    function.argtypes = types
    return function


atlas = bytearray()
for size, bold in [(14, 0), (16, 0), (16, 1), (30, 1)]:
    for char in range(32, 127):
        mask = c.create_string_buffer(40 * 40)
        surface = api("image_surface_create_for_data", ptr, ptr, integer, integer,
                      integer, integer)(mask, 2, 40, 40, 40)
        ctx = api("create", ptr, ptr)(surface)
        api("select_font_face", None, ptr, c.c_char_p, integer, integer)(
            ctx, b"DejaVu Sans", 0, bold)
        api("set_font_size", None, ptr, real)(ctx, size)
        extents = (real * 6)()
        api("text_extents", None, ptr, c.c_char_p, ptr)(ctx, bytes([char]), extents)
        api("move_to", None, ptr, real, real)(ctx, 1, size)
        api("show_text", None, ptr, c.c_char_p)(ctx, bytes([char]))
        api("surface_flush", None, ptr)(surface)
        atlas.append(round(extents[4]))
        atlas.extend(mask.raw)
        api("destroy", None, ptr)(ctx)
        api("surface_destroy", None, ptr)(surface)
Path("assets/atlas").write_bytes(atlas)
