<a href="https://github.com/OstellaDesign/OstellaDesign/blob/main/gradus/phoenix.md"><img src="https://raw.githubusercontent.com/OstellaDesign/OstellaDesign/main/assets/gradus/phoenix.png" width="72" height="72" alt="PHOENIX · The Phoenix" align="right"></a>

# GENESIS

Genesis is a portable Windows studio for watching patterns grow from simple rules. Explore Conway’s Game of Life, elementary cellular automata, L-systems, Gray–Scott reaction–diffusion, and diffusion-limited aggregation. Play continuously or pause and advance one step to see how a pattern changes.

**[Download Genesis for Windows x64](https://github.com/OstellaDesign/genesis/releases/latest/download/genesis.exe)** · [Release notes, source, and checksums](https://github.com/OstellaDesign/genesis/releases/latest)

[Watch Genesis in action](https://ostella.design/applications/genesis/)

![Genesis Studio with Game of Life controls beside a field of green cells.](docs/genesis-life.png)

Conway’s Game of Life with the Random Sparse seed reapplied immediately after resizing to 373 × 373.

## Run on Windows

Save `genesis.exe` in a writable folder and open it. Press **1** to enter the studio.

The executable is unsigned. To check your download, run `Get-FileHash .\genesis.exe -Algorithm SHA256` in PowerShell from the download folder and compare the result with [SHA256SUMS.txt](https://github.com/OstellaDesign/genesis/releases/latest/download/SHA256SUMS.txt).

- Choose a **Rule** and try a different starting pattern under **Seed**.
- Adjust the **Speed** and **Grid** sliders. Changing grid dimensions restarts the current rule at the new size. Press **Space** to play or pause, **N** to advance one step, or **R** to reseed.
- Choose **Export PNG** or press **Ctrl+E** to save the current generation. The confirmation links to the output folder.
- Press **F11** to maximize or restore the window or **Ctrl+B** to show or hide the sidebar.

## Pattern example

![Genesis Studio showing generations of Rule 30 building a green triangular pattern from a single cell.](docs/genesis-rule-30.png)

A single cell grows into the triangular pattern of Rule 30. Each row is one generation.

## Build from source

See the [Windows build guide](build.md) for the static Qt SDK and tests.

## Gradus identity

**[PHOENIX](https://github.com/OstellaDesign/OstellaDesign/blob/main/gradus/phoenix.md) · The Phoenix.** A different seed can give the same rule a new form.

## About this project

I’m a graphic designer who builds software as a hobby with AI assistance. Try it on your own setup before relying on it for important work. Bug reports and constructive feedback are welcome.

Made by **OstellaDesign**. First-party code is available under [GPL-3.0-or-later](LICENSE). [Third-party notices](third_party/index.md)
