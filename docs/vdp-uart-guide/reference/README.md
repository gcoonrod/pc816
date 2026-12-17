# Reference code

The project's board-independent code, copied with its host tests when this bundle was packed (see
`../STAMP`). None of it includes an Arduino or AVR header.

| Folder | What it is |
|---|---|
| `vdp_core/` | The VRAM test and its diagnosis, the 6 x 8 font and text screen, the pin map, CRCs, the bench protocol, and the demos |
| `vdp_driver/` | The VDP driver: register copies and access spacing, over whatever `vdp::bus` a build links |
| `term_core/` | The terminal: UTF-8 decoding, the glyph map and widths, the parser, the screen model, key maps, settings and Set-Up |
| `render.py` | The reference renderer: a VDP state rendered from TI's rules, with the status flags it predicts (Python 3, NumPy) |
| `test/` | The host tests for the three libraries (Unity), and `host/`, which stands in for the Arduino core |

The tests run on the host with PlatformIO, from this folder:

```sh
pio test -e native
```

`render.py`'s own tests and the rev 2 board model's tests stay in the project: they need code that isn't
bundled.
