# cburnett piece set

Chess pieces by [Colin M.L. Burnett](https://en.wikipedia.org/wiki/User:Cburnett),
licensed under the [GNU GPL v2 or later](https://www.gnu.org/licenses/gpl-2.0.txt)
(used here under GPL v3).

The SVG files come from the [lichess](https://github.com/lichess-org/lila) repository
(`public/piece/cburnett`). They were rendered to 256x256 PNGs with

```sh
rsvg-convert -w 256 -h 256 -o wK.png wK.svg
```

The build copies the PNGs into a `pieces` folder next to `chess.exe`, where
`BoardView::loadImages()` loads them with GDI+.
