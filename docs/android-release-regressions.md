# Android release regression checks

The 0.23.9 preview (41) native build passed an emulated cold start but lost fixes that were present on other branches. Keep these checks with the release checkout, not a local staging patch or a separate feature branch.

- **Bottom controls and system bars:** Targeting SDK 35 activates edge-to-edge on Android 15 and later. The outer window must reserve system bar and cutout insets, including the side navigation bar in landscape. Use the maximum of the bar and keyboard insets on each edge, not their sum. Check the actual packaged app on Android 15+, in portrait and landscape, using both three-button and gesture navigation, with the keyboard open and closed. A DEX build or the ARM64 host layout verifier cannot establish this.
- **Upgrade startup:** Verify both an empty workspace and an upgrade over a saved Studio override with a different declaration set. The packaged native image stays active, the old override is backed up, and unrelated user files remain untouched. Do not treat matching error screens as a successful differential startup test.
- **Wiki Quick Start:** The source engine alone is not the catalogue. Ship the expanded entries and search index on the same release branch and open “quick-start” through the packaged graphical Wiki. A nonempty Wiki for an older entry such as “cons” is not a sufficient check.

The native Android bundle runtime gate uses the package's exact startup image and checks the cold layout, graphical Quick Start, upgrade recovery, and native Assistant service. Run it before assembling the unsigned package. Record which checks ran in the commit and distinguish hardware results from emulation.
