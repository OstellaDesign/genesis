# GENESIS

GENESIS is a portable Windows studio for watching patterns grow from simple rules. Explore Conway's Game of Life, elementary cellular automata, L-systems, Gray–Scott reaction–diffusion, and diffusion-limited aggregation. Play continuously or pause and advance one step to see how a pattern changes.

[Watch Genesis in action](https://ostella.design/applications/genesis/)

![Genesis Studio with Game of Life controls beside a field of green cells.](docs/genesis-life.png)

Conway's Game of Life with the Random Sparse seed reapplied immediately after resizing to 373 × 373.

## Run on Windows

[Download GENESIS for Windows x64](https://github.com/OstellaDesign/genesis/releases/download/v0.1.6/genesis.exe). Open the unsigned `genesis.exe` from a writable folder and press **1** to enter the studio.

- Choose a **Rule** and try a different starting pattern under **Seed**.
- Adjust the **Speed** and **Grid** sliders. Changing grid dimensions restarts the current rule at the new size. Press **Space** to play or pause, **N** to advance one step, or **R** to reseed.
- Choose **Export PNG** or press **Ctrl+E** to save the current generation. The confirmation links to the output folder.
- Press **F11** to maximize or restore the window or **Ctrl+B** to show or hide the sidebar.

[Release notes, source archives, and checksums](https://github.com/OstellaDesign/genesis/releases/tag/v0.1.6)

## Pattern example

![Genesis Studio showing generations of Rule 30 building a green triangular pattern from a single cell.](docs/genesis-rule-30.png)

A single cell grows into the triangular pattern of Rule 30. Each row is one generation.

## Build from source

See the [Windows build guide](build.md) for the static Qt SDK and tests.

## Gradus identity

GENESIS carries the Gradus identity **PHOENIX (The Phoenix)**. Try a different seed to see how the same rule can produce a new form.

[Explore the Gradus identities](https://github.com/OstellaDesign#gradus-identities)

## About this project

I’m a graphic designer by trade. I build software for fun in my spare time, and this is a hobby project I vibe-coded with AI assistance. I’m learning as I go, so expect the occasional bug or rough edge. Give it a try on your own setup before relying on it for important work. Bug reports and constructive feedback are welcome, and I’ll get to them as time allows.

Made by OstellaDesign. The first-party code uses [GPL-3.0-or-later](LICENSE). [Third-party notices](third_party/index.md)
