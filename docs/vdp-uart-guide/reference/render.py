"""The reference renderer: what the TMS9118 should display for 8 registers and 16 KB of VRAM.

Written from the TI documents (DM = TMS9918A data manual, Nov 1982; PG = Programmer's Guide SPPU004).
It is the single source of expected results: the picture for capture checks, and the status flags
(5S, fifth-sprite number, C) for the electronic checks (vdp-mode-tests design D5).

Where the manual is silent or unclear, the renderer refuses (UnsupportedSetting) instead of guessing,
so no test can come to depend on undocumented behaviour:
- mode-bit combinations other than the four modes (DM p. 2-5)
- Graphics II with R3's low 7 bits or R4's low 2 bits not all 1s (DM p. 2-20: "must be set to all 1s")
- 16x16 sprites whose name has either of its two low bits set (Figure 2-21 shows 32-byte blocks; the
  manual doesn't say how the low bits are used)
- coincidence involving a sprite that is hidden by the four-per-line rule, or a 5S frame whose
  fifth-sprite number differs from line to line: the prediction is marked ambiguous instead
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np

from . import tms
from .tms import Mode


class UnsupportedSetting(ValueError):
    """The screen depends on behaviour the TI documents don't define."""


@dataclass(frozen=True)
class Flags:
    """Status flags a frame should produce (DM §2.3 p. 2-11), or None where not predictable."""

    fifth: bool  # 5S
    fifth_number: int | None  # valid when fifth is True and unambiguous
    coincidence: bool | None  # None: ambiguous (see module docstring)


@dataclass
class Frame:
    pixels: np.ndarray  # (FRAME_H, FRAME_W) uint8 colour codes as displayed; colour 0 = transparent backdrop
    mode: Mode
    blanked: bool
    active: tuple[int, int, int, int]  # x, y, w, h of the active area in frame pixels
    flags: Flags | None  # None when blanked or in text mode: the DM doesn't define the flags there


def render(screen: tms.Screen) -> Frame:
    regs, vram = screen.regs, np.frombuffer(bytes(screen.vram), dtype=np.uint8)
    mode = tms.mode_of(regs)  # raises UndocumentedMode
    backdrop = regs[7] & 0x0F
    frame = np.full((tms.FRAME_H, tms.FRAME_W), backdrop, dtype=np.uint8)
    if mode is Mode.TEXT:
        x0, w = tms.TEXT_LEFT_BORDER, tms.TEXT_ACTIVE_W
    else:
        x0, w = tms.LEFT_BORDER, tms.ACTIVE_W
    active = (x0, tms.TOP_BORDER, w, tms.ACTIVE_H)
    _check_settings(regs, vram, mode)
    if not regs[1] & tms.R1_ENABLE:
        # Blanking shows the border colour only (DM §2.2.2 p. 2-5).
        return Frame(frame, mode, True, active, None)

    if mode is Mode.GRAPHICS1:
        plane = _graphics(regs, vram, thirds=False)
    elif mode is Mode.GRAPHICS2:
        plane = _graphics(regs, vram, thirds=True)
    elif mode is Mode.MULTICOLOR:
        plane = _multicolor(regs, vram)
    else:
        plane = _text(regs, vram)

    if mode is Mode.TEXT:
        # Sprites aren't shown in text mode (DM p. 2-25), but the manual doesn't say what the status
        # register reads there, and on the bench (2026-11-24) the VDP reported 5S with number 1 every
        # frame whatever the sprite table held. So no flags are predicted, as for a blanked display.
        flags = None
    else:
        flags = _sprites(regs, vram, plane)

    plane = np.where(plane == 0, backdrop, plane)  # transparent shows the backdrop (DM p. 2-12)
    frame[tms.TOP_BORDER : tms.TOP_BORDER + tms.ACTIVE_H, x0 : x0 + w] = plane
    return Frame(frame, mode, False, active, flags)


def _check_settings(regs, vram, mode: Mode) -> None:
    if mode is Mode.GRAPHICS2 and ((regs[3] & 0x7F) != 0x7F or (regs[4] & 0x03) != 0x03):
        raise UnsupportedSetting(
            f"Graphics II needs R3 = 7F/FF and R4 = 03/07 (DM p. 2-20); got R3={regs[3]:02X} R4={regs[4]:02X}"
        )
    if mode is not Mode.TEXT and regs[1] & tms.R1_SIZE:
        sa = tms.sprite_attr_base(regs)
        for i in range(32):
            y = vram[sa + 4 * i]
            if y == tms.SPRITE_TERMINATOR:
                break
            if vram[sa + 4 * i + 2] & 0x03:
                raise UnsupportedSetting(
                    f"sprite {i}: 16x16 sprite name {vram[sa + 4 * i + 2]:02X} has its low bits set; "
                    "the manual doesn't define them (Figure 2-21 p. 2-28)"
                )


def _colour_pixels(bits: np.ndarray, colour: np.ndarray) -> np.ndarray:
    """bits (..., n) 0/1 and colour bytes (...) -> colour codes: high nibble for 1s, low for 0s."""
    fg = (colour >> 4)[..., None]
    bg = (colour & 0x0F)[..., None]
    return np.where(bits.astype(bool), fg, bg).astype(np.uint8)


def _graphics(regs, vram, *, thirds: bool) -> np.ndarray:
    """Graphics I (DM pp. 2-17 to 2-19) and Graphics II (DM pp. 2-19 to 2-20, Figure 2-12)."""
    nb, pb, cb = tms.name_base(regs), tms.pattern_base(regs), tms.colour_base(regs)
    names = vram[nb : nb + 768].astype(np.int64).reshape(24, 32)
    out = np.empty((24, 8, 32, 8), dtype=np.uint8)
    third = (np.arange(24) // 8)[:, None] * 0x800 if thirds else 0
    for y in range(8):
        if thirds:
            # Each third of the screen has its own 2 KB pattern and colour block; a colour byte per row.
            pat = vram[pb + third + names * 8 + y]
            col = vram[cb + third + names * 8 + y]
        else:
            # One colour byte covers 8 consecutive patterns (DM Figure 2-10).
            pat = vram[pb + names * 8 + y]
            col = vram[cb + names // 8]
        bits = np.unpackbits(pat[..., None], axis=-1)  # MSB first: leftmost pixel (DM p. 2-18)
        out[:, y] = _colour_pixels(bits, col)
    return out.reshape(192, 256)


def _multicolor(regs, vram) -> np.ndarray:
    """Multicolor (DM pp. 2-21 to 2-23): name row r uses pattern bytes 2(r mod 4) and 2(r mod 4)+1."""
    nb, pb = tms.name_base(regs), tms.pattern_base(regs)
    names = vram[nb : nb + 768].astype(np.int64).reshape(24, 32)
    out = np.empty((24, 8, 32, 8), dtype=np.uint8)
    rows = np.arange(24)[:, None]
    for y in range(8):
        byte = vram[pb + names * 8 + (rows % 4) * 2 + y // 4]
        left, right = byte >> 4, byte & 0x0F  # high nibble is the left 4x4 block (Figure 2-14)
        out[:, y, :, :4] = left[..., None]
        out[:, y, :, 4:] = right[..., None]
    return out.reshape(192, 256)


def _text(regs, vram) -> np.ndarray:
    """Text (DM pp. 2-23 to 2-24): 40x24 cells of 6x8; top 6 bits of each byte; colours from R7."""
    nb, pb = tms.name_base(regs), tms.pattern_base(regs)
    names = vram[nb : nb + 960].astype(np.int64).reshape(24, 40)
    fg, bg = regs[7] >> 4, regs[7] & 0x0F
    out = np.empty((24, 8, 40, 6), dtype=np.uint8)
    for y in range(8):
        bits = np.unpackbits(vram[pb + names * 8 + y][..., None], axis=-1)[..., :6]
        out[:, y] = np.where(bits.astype(bool), fg, bg)
    return out.reshape(192, 240)


@dataclass
class _Sprite:
    number: int
    top: int  # first active line
    x: int  # leftmost pixel (EC applied)
    name: int
    colour: int


def sprite_list(regs, vram) -> list[_Sprite]:
    """Sprites in table order up to the terminator (DM §2.4.5 pp. 2-25 to 2-27)."""
    sa = tms.sprite_attr_base(regs)
    out = []
    for i in range(32):
        y, x, name, attr = (int(v) for v in vram[sa + 4 * i : sa + 4 * i + 4])
        if y == tms.SPRITE_TERMINATOR:  # Y = 208 ends sprite processing (p. 2-27)
            break
        y_signed = y - 256 if y >= 0xE1 else y  # E1-FF bleed in from the top (p. 2-26)
        top = y_signed + 1  # Y = -1 butts the sprite against the top edge (p. 2-26)
        if attr & 0x80:
            x -= 32  # early clock shifts the sprite 32 pixels left (p. 2-26)
        out.append(_Sprite(i, top, x, name, attr & 0x0F))
    return out


def _sprite_row_bits(regs, vram, s: _Sprite, row: int) -> np.ndarray:
    """The sprite's pixels on one of its displayed rows, as 0/1, magnification applied."""
    size16, mag = bool(regs[1] & tms.R1_SIZE), 2 if regs[1] & tms.R1_MAG else 1
    sp = tms.sprite_pattern_base(regs)
    r = row // mag
    if size16:
        # 32 bytes: rows 0-15 of the left half, then rows 0-15 of the right half (Figure 2-21 p. 2-28).
        left = vram[sp + s.name * 8 + r]
        right = vram[sp + s.name * 8 + 16 + r]
        bits = np.unpackbits(np.array([left, right], dtype=np.uint8))
    else:
        bits = np.unpackbits(np.array([vram[sp + s.name * 8 + r]], dtype=np.uint8))
    return np.repeat(bits, mag)  # MAG doubles each pixel both ways (Table 2-5)


def _sprites(regs, vram, plane: np.ndarray) -> Flags:
    size = (16 if regs[1] & tms.R1_SIZE else 8) * (2 if regs[1] & tms.R1_MAG else 1)
    sprites = sprite_list(regs, vram)
    fifth_numbers: set[int] = set()
    coincidence = False
    ambiguous_c = False
    pad = 64  # sprites reach 32 px left (EC) or right of the active area; pad so no clipping is needed
    for line in range(-64, 256):
        on_line = [s for s in sprites if s.top <= line < s.top + size]
        if not on_line:
            continue
        in_active = 0 <= line < tms.ACTIVE_H
        if in_active and len(on_line) > 4:
            fifth_numbers.add(on_line[4].number)  # four highest-priority shown, fifth flagged (DM p. 2-26)
        shown = on_line[:4] if in_active else on_line
        cover = np.zeros(256 + 2 * pad, dtype=np.uint8)
        hidden = np.zeros(256 + 2 * pad, dtype=np.uint8)
        for k, s in enumerate(on_line):
            bits = _sprite_row_bits(regs, vram, s, line - s.top)
            lo = s.x + pad
            if s in shown:
                cover[lo : lo + size] += bits
            else:
                hidden[lo : lo + size] += bits
            if in_active and k < 4 and s.colour != 0:
                for x in np.nonzero(bits)[0] + s.x:
                    # Lower-numbered sprites have priority; colour 0 draws nothing (DM p. 2-12, p. 2-25).
                    if 0 <= x < 256 and not _drawn(plane, line, x):
                        _draw(plane, line, x, s.colour)
        if in_active:
            _clear_drawn(plane, line)
        on_screen = slice(pad, pad + 256)
        if in_active and (cover[on_screen] >= 2).any():
            coincidence = True  # overlapping set bits, transparent sprites included (DM §2.3.2 p. 2-11)
        # Overlaps the manual doesn't pin down: off the active area (it says they count, but not how
        # the VDP sees pixels it never scans), or involving a sprite hidden by the four-per-line rule.
        off = np.ones(256 + 2 * pad, dtype=bool)
        off[on_screen] = not in_active
        if ((cover + hidden) >= 2)[off].any() or ((hidden >= 1) & ((cover + hidden) >= 2)).any():
            ambiguous_c = True
    fifth = bool(fifth_numbers)
    number = next(iter(fifth_numbers)) if len(fifth_numbers) == 1 else None
    return Flags(fifth, number, None if ambiguous_c and not coincidence else coincidence)


# Sprite drawing marks pixels with bit 4 set (colour codes are 0-15) so lower-numbered sprites win;
# _clear_drawn strips the mark once the line is done.
def _drawn(plane: np.ndarray, line: int, x: int) -> bool:
    return bool(plane[line, x] & 0x10)


def _draw(plane: np.ndarray, line: int, x: int, colour: int) -> None:
    plane[line, x] = 0x10 | colour


def _clear_drawn(plane: np.ndarray, line: int) -> None:
    plane[line] &= 0x0F


def to_rgb(pixels: np.ndarray, scale: int = 1) -> np.ndarray:
    """Nominal-colour RGB image of a frame, for evidence images (not for judging)."""
    lut = np.array(tms.NOMINAL_RGB, dtype=np.uint8)
    rgb = lut[pixels]
    if scale > 1:
        rgb = rgb.repeat(scale, axis=0).repeat(scale, axis=1)
    return rgb
