# Verify visible UI outcomes, not only hit targets

An interactive region can receive the correct input even when the user's visual cue is missing or hidden behind another element. A click test alone cannot prove the experience is usable; a screenshot alone cannot prove the controls work. Test both against the same scene, state, view, and runtime build.

## Evidence contract

1. Establish exact project, artwork, runtime, resolution, camera, and state identities. A rendered image from a previous build is not evidence for the new one.
2. Confirm interaction separately: the control's intended bounds and hit behavior, disabled/hidden behavior, and the state change it performs. Include both in-bounds and out-of-bounds input.
3. Confirm the rendered outcome: visible text or icon when selected and unselected, sufficient spacing between semantic regions, expected clipping, and draw order. Use actual rendered pixels or a visual comparison, not just serialized coordinates.
4. Exercise all important combinations and old-save defaults. For variants that should preserve artwork, compare pixels in protected regions and keep a separate tolerance for intentionally remapped colors.
5. Preserve failing captures and repeat the exact fixture after making the smallest correction. Don't alter the fixture's expected view or state merely to obtain a green result.

## Small standalone teaching fixture

`examples/cpp/ui-visible-evidence.cpp` draws simple colored rectangles into a fixed 32 × 16 RGB buffer. It uses an abstract gold-standard ink region as a label, not real text or copyrighted artwork. A selected swatch can intentionally lose the label, and a subsequently drawn help caption can cover that label. The click target remains identical in both bad visual states. The fixture reports three independent observations: hit, valid nonoverlapping declared geometry, and label pixels.

Compile and run with no dependencies beyond standard C++17:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g examples/cpp/ui-visible-evidence.cpp -o /tmp/ui-evidence-debug
/tmp/ui-evidence-debug
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -DNDEBUG examples/cpp/ui-visible-evidence.cpp -o /tmp/ui-evidence-release
/tmp/ui-evidence-release
```

The two configurations passed 36 explicit checks each on Linux. The fixture exhausts all eight combinations of selected/unselected, hidden-label defect enabled/disabled, and help overlap enabled/disabled, plus four geometry boundaries. Three deliberately changed implementations were separately compiled in Release: omitting the pixel check (5 expected failures), omitting the overlap check (4), and hiding the label in otherwise valid selected states (2). All returned nonzero. The primary tests do not depend on `assert`, so they remain active under `NDEBUG`.

## Why both checks matter

A real game-authoring case passed its native color-button picking tests but a later actual SDL capture exposed two missed issues: a selected color name disappeared, and a help caption overlapped an accent row. The screenshot was preserved and the candidate held for correction. Neither a hit-box test nor an asset-level palette comparison could establish the entire wardrobe's visible usability. No project-specific code, state, images, or recordings are included here.

## Limits

This toy buffer checks exactly known synthetic pixels and simple rectangular geometry. It does not replace testing actual fonts, GPU/SDL rendering, alpha, clipping, focus, controller input, accessibility color contrast, scaling/letterboxing, or physical Windows play. In a real GUI choose an appropriate pixel oracle and visual inspection; don't claim exact image equivalence where the renderer or font is intentionally different. Use real interactive and rendered smoke tests under the project-specific acceptance criteria.
