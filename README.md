# st

Personal build of [suckless st](https://st.suckless.org) with the Kitty graphics protocol and a stack of community patches.

See [`UPSTREAM.md`](UPSTREAM.md) for the original st-graphics README.

## Acknowledgements

- **[Sergei Grechanik](https://github.com/sergei-grechanik)** — author of [st-graphics](https://github.com/sergei-grechanik/st-graphics), the fork that adds the Kitty graphics protocol to st (Unicode placeholders, classic placement, image cache). This build is based on his `graphics-with-patches` branch.
- **[suckless](https://suckless.org)** — original [st](https://st.suckless.org) and the [patch ecosystem](https://st.suckless.org/patches/).
- Individual patch authors credited at their respective patch pages on suckless.org.

## Lineage

1. **Base:** [suckless st 0.9.3](https://git.suckless.org/st/) — the simple terminal.
2. **Graphics:** [sergei-grechanik/st-graphics](https://github.com/sergei-grechanik/st-graphics) by Sergei Grechanik.
3. **Patches:** community patches from [suckless.org/patches](https://st.suckless.org/patches/) on top.
4. **Local tweaks:** see [Local changes](#local-changes).

## Patches applied

Patch sources kept in [`patches/`](patches/) for provenance.

| Patch | Upstream link |
|---|---|
| bold-is-not-bright | https://st.suckless.org/patches/bold-is-not-bright/ |
| hidecursor | https://st.suckless.org/patches/hidecursor/ |
| anysize | https://st.suckless.org/patches/anysize/ |
| boxdraw_v2 | https://st.suckless.org/patches/boxdraw/ |
| clipboard | https://st.suckless.org/patches/clipboard/ |
| csi_22_23 | https://st.suckless.org/patches/csi_22_23/ |
| defaultfontsize | https://st.suckless.org/patches/defaultfontsize/ |
| externalpipe (from the base branch, no file) | https://st.suckless.org/patches/externalpipe/ |
| font2 | https://st.suckless.org/patches/font2/ |
| glyph-wide-support (boxdraw variant) | https://st.suckless.org/patches/glyph_wide_support/ |
| ligatures (boxdraw variant) | https://st.suckless.org/patches/ligatures/ |
| newterm | https://st.suckless.org/patches/newterm/ |
| scrollback | https://st.suckless.org/patches/scrollback/ |
| scrollback-mouse | https://st.suckless.org/patches/scrollback/ |
| scrollback-mouse-altscreen | https://st.suckless.org/patches/scrollback/ |
| application-sync (Synchronized-Updates; from the base branch, no file) | https://st.suckless.org/patches/synchronized-updates/ |
| undercurl | https://st.suckless.org/patches/undercurl/ |
| vertcenter | https://st.suckless.org/patches/vertcenter/ |

## Local changes

On top of the patched tree:

- **No auto-snap to bottom on output.** New output keeps the scroll position. Scroll up, select text, switch windows — terminal stays put when new output arrives. Use `Shift+PgDn` or scroll wheel down to return to the bottom.
- **Shift+Enter sends CSI-u (`\033[13;2u`).** Restores extended-key reporting for apps that use the kitty keyboard protocol, so Shift+Enter inserts a newline instead of submitting.
- **Reflow on resize.** `tresize` rewraps content to the new column count instead of clipping/padding at the old width — covering both the live screen and scrollback history. Lines joined by `ATTR_WRAP` are re-laid-out; wide-char pairs stay intact. Image placements are dropped on resize (cells blanked; kitty clients re-place), so images flicker/reload rather than corrupt. The alternate screen is never reflowed (clip/pad, so TUIs are unaffected).
- **modifyOtherKeys.** `CSI > 4 ; 2 m` (what tmux's `extkeys` feature sends) turns on the same CSI-u encoder as the kitty handshake, so Ctrl+Enter, Ctrl+Shift+letter and Ctrl+I vs Tab reach apps through tmux. The code is the unshifted key (Ctrl+Shift+1 = `CSI 49;6u`). RIS turns both modes off (a killed tmux would leave them on).
- **Links.** A click opens a URL, an OSC 8 link or a file path (`src/x.c:120`), also when it wraps over lines. `st-open` decides with what; the one here calls `xdg-open`.
- **Notifications.** OSC 9, OSC 777 and, if `bellnotify` is on, the bell go to `notify-send` while the window is not focused.
- **A picture behind the text.** st draws the pixmap named by the root window property `_ST_BACKGROUND_IMAGE`, if there is one.
- **OSC 8 links** get a dotted underline; the link under the pointer gets a solid one.
- **Font fallback fix.** When fontconfig's fallback match lacks the glyph (it returned Noto Color Emoji for ⛀⛁), `xfallbackfont` walks the sorted set for a font that has it. Before, the blank was cached for the session. A fallback glyph wider than its cells (⛀: 15 px of ink in a 10 px cell) draws from a shrunk copy of its font, centered (`xfitglyph`).
- **terminfo** adds `Cs`/`Cr` (cursor colour through tmux).

## Build

```sh
make
sudo make install
```

Dependencies: X11, Xft, Xrender, fontconfig, freetype2, harfbuzz, imlib2, zlib, pkg-config. Colors and font are in `theme.h`; after an edit, delete `config.h`, then `make`.

## Terminfo

`make install` puts it in place for the user who runs it. For another user: `tic -sx st.info`.

For tmux passthrough of graphics: `set -g allow-passthrough on` in `tmux.conf` (tmux ≥ 3.4).

## License

MIT/X (suckless). See [`LICENSE`](LICENSE).
