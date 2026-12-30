# Select an exact pixel palette without changing the sprite shape

Use a small set of explicitly tagged RGB keys to recolor pixel art, preserving the authored silhouette, shading regions, alpha, and non-key pixels. This technique is useful for skin, eyes, hair, clothes, and other interchangeable game art. It complements but is not the same as a time-driven palette animation.

## Preserve the source and validate first

- Keep one immutable original image and a separate, selected variant. Multiple keys can represent highlight, midtone, and shadow; make each target a deliberate palette entry, rather than painting a second mask over a sprite.
- Check image dimensions, pixel storage, and palette limits before allocation or indexing in a real renderer. Reject duplicate source keys before touching the output, so the choice is unambiguous.
- Compare the exact original RGB of each pixel, not a broad color-distance threshold. In this example, a fully transparent pixel is left completely unchanged; nonzero alpha is copied exactly. Every non-key RGB byte remains intact.
- Do not feed a selected variant back in as the next selection source. A bound copy and validation-before-commit ensure A → B → A returns the exact original A rendering; a rule mapping A to B cannot then cascade to a second rule mapping B to C.

The [standalone C++17 example](exact-palette-selection.cpp) uses only fixed arrays and a maximum of eight pixels and four color keys. It illustrates a tiny immutable-source selection transaction, not an optimized image decoder, texture cache, or native renderer. The real Relic development work independently verifies actual SDL pixel and state behavior; this example does not depend on Relic or claim native rendering.

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g exact-palette-selection.cpp -o palette-debug
./palette-debug
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O3 -DNDEBUG exact-palette-selection.cpp -o palette-release
./palette-release
```

On Linux x86-64 GCC 14.2, both direct builds exited zero with `TOTAL 20/20`, identical output. Three separately compiled deliberate defect controls rejected the omission of the transparent-pixel guard, duplicate-key check, and original-pixel/noncascading mapping. Tests cover full and partial alpha, a near-match pixel, independent variants, reordered rules, unchanged destination on refusal and the exact capacity boundary. No Windows, CMake, sanitizer, file I/O or performance claim is made.

**Where this does not apply:** A palette is not a generic hue shift. Its key colors must be deliberately reserved in source art, and several shades may be needed to preserve the appearance of shadows and highlights. Alpha-zero handling and RGB representation must match the renderer's image contract (including whether it uses premultiplied alpha). The tiny example's fixed capacity is educational; real sprite engines need a checked image extent and bounded cache ownership separate from the palette map.
