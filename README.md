# Light, Simulated

A reader about path tracing, and the renderer it builds.

- **Read:** open `reader/index.html` in a browser. It works offline.
- **On paper:** `make pdf` makes `reader/light-simulated.pdf` (not kept in git).
- **Run:** `make` lists what you can do; `make ch04` builds and renders one chapter into `code/out/`.

| Folder | Contents |
|---|---|
| `code/pt/` | the renderer, as a set of small headers |
| `code/chapters/` | one program per chapter |
| `code/tests/` | checks on the mathematics, run with `make test` |
| `reader/src/` | the text, in Markdown |
| `PLAN.md` | the plan for the reader, before and after consulting sources |

## Rendering

Needs g++ (or clang with OpenMP) and make. `QUALITY=0.1 make ch04` uses a tenth of the
samples. `make all` renders everything at full quality, which takes over half an hour on
32 threads, so start with `QUALITY=0.05 make all`.

    cd code
    ./build/12_environment sky.hdr       # light a scene with your own environment map
    ./build/18_final 800 500 out/x.png   # the final image at another size

## Rebuilding the reader

Needs Python 3, pandoc and ImageMagick: `make reader`.
`make pdf` makes the PDF too, which also needs Chrome or Chromium, and pdftotext. Code fragments are
cut from the source files, between `//: begin name` and `//: end name`, and pictures are
taken from `code/out/`. Mind that a quick low-quality render overwrites the good picture there, and
that the next rebuild would then use it.

The formulas use the STIX Two Math font, under the SIL Open Font License (`reader/fonts/OFL.txt`).
