> [!WARNING]
> **TEST MODEL R5.** The meshes and slicing have been checked. A complete physical build of R5 is still unverified. A display cracked while fitting an earlier prototype. Stop if the glass binds.

# Archive · MIA R5 · Doghouse clock and CO₂ monitor enclosure

[Русский](README.md) · [Download 3MF](https://github.com/jekeam/esphome-mia-co2/releases/download/mia-r5-test/Mia-R5.3mf) · [Rotate the model](https://jekeam.github.io/esphome-mia-co2/) · [STL](STL/) · [Firmware](../../../README.md) · [Personal use only](LICENSE.md)

![Rendered views of the enclosure](media/Mia-R5.png)

Mia reacts to CO₂ levels and curls up at night. Air enters through the floor below the SCD41 and leaves through the brick chimney. The controller vents through the opposite roof slope. Thermal isolation still needs physical testing.

## Fit and printing

The enclosure measures 83.9 × 45.9 × 87.2 mm. Check your GeekMagicClock revision before printing. The design assumes a 28 × 35 × 1.6 mm board, a 240 × 240 display approximately 31.5 × 33.75 × 2 mm and a 21.71 × 13.46 mm SCD41 breakout with an 8.4 mm sensor projection.

Open the full-size 3MF as a Bambu Studio project. For STL printing use four copies of 04_foot and one of every other part. Bambu Lab A1, 0.4 mm nozzle, PLA Lite, 0.2 mm layers, three walls, 12% cubic infill, automatic supports and 10 mm outer brim. Estimated consumption is 100 g in 4 h 17 min.

## Assembly

1. Clear supports from the tracks and threads. Test the bar, rear panel and roof with the case empty.
2. Disconnect power. Seat the display from inside with the ribbon at the bottom. Lower 09_Bar into the guides and slide it sideways to lock. Keep pressure off the glass.
3. Slide the controller along the lower rails. Check for ribbon tension or pinching. The nominal screen-to-board gap is 1 mm.
4. Slide the SCD41 into the side grooves from behind with the membrane facing the air channel. Pass the wires through the divider.
5. Lower the rear panel to retain both boards. Check USB access. Slide the roof forward from the rear and insert the chimney from above.
6. Screw in the feet gently. Extend the front pair equally for a slight tilt while keeping threads engaged.

![CAD render of the interior](media/inside.png)
