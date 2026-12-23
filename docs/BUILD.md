# Building Theodor

Print all parts and test the electronics on the desk first (firmware sketches `01` to `08`). It is much easier to fix a wire before it is inside.

Left and right are the robot's own, seen from behind.

![Numbered parts](images/parts_numbered.jpg)

## 1. Glue

Super glue: sensor hood 00 + 01, head body halves 08 + 09 along the seam, wedge 26 and grille disc 27 into the head body, cross bracket 18 onto the face 07, front blocks 22 and 24 onto the shovel 02, and head ring 16 onto the head shell 17. **Leave the wire cover 28 loose.** It is held by screws so you can always get back in.

## 2. Base

![Base](images/housing_step1_base.png)

Solder a 100 nF capacitor across the two tabs of each motor before you fit it.

## 3. Power board, bay shell, servo

![Body](images/housing_step2_body.png)

The pictures show the older lid. The new lid 11 also has a window at the front right, three screw blocks and four small posts.

1. Plug the battery, motors, servo and edge-sensor wires into the board before the bay shell 12 closes over it.
2. Lead all wires to the head **straight up through the window in the lid**.
3. Screw the lid down with 3 x M2 x 8.

## 4. Sensors and bumper

![Bumper](images/housing_step3_bumper.png)

The six sensor wires lie flat in two layers. They run through the slot at the front of the bay shell and then through the tunnel under the left side of the head. Tape them into a flat ribbon first. Do not run them round the outside of the head.

## 5. Head

1. Speaker into its round cup, XIAO on its shelf with the camera at the front and the pins facing back.
2. Screen onto the face 07 with brackets 05 and 06 (2 x M2 x 6). Slide the face into the head body and fix it with 2 x M2 x 8 at the top.
3. Arms 03 and 04 onto the head body (2 x M2 x 8 each), servo horn into the left arm (2 x M2 x 6).
4. Back plate 10 with 2 x M2 x 8. All plugs and wires come out through its window.
5. Head onto the servo. Right arm onto its pivot with the washer and the M3 x 10 screw.

## 6. Wires and cover (new in v3)

![Under the cover](images/xray.jpg)

1. Screw the amplifier onto the two round posts on the lid with 2 x M2 x 5, header pins pointing up, speaker pads to the left. It used to sit inside the head, where its plugs had no room.
2. Plug the wires in from the [wiring table](WIRING.md). Use 10 cm wires here.
3. Lay the wires in a loose loop between the head and the lid, and hold them together with one small cable tie. They must have some slack, because the head moves.
4. Tilt the head up and down by hand. Nothing should pull.
5. Slide the wire cover 28 on from behind and above. Its slots go over the cross bar of the body shell. Fix it with 3 x M2 x 6, one on each side and one at the back.
6. Tilt the head again. The curved back of the ring 16 slides inside the cover with about 0.5 mm of space.

## 7. Finish

1. Body shell 19 onto the lid: M2 x 8 on the right, M2 x 6 on the left.
2. Head shell 17 with the ring: 2 x M2 x 10 on each side.
3. Tracks and idler wheels with the M3 x 20 screws. They must turn freely.
4. Side pods 20 and 21: a 7.5 mm piece of filament as a pin, then glue.

If you put the body shell on before the cover, the order still works: the cover comes off and goes on without removing anything else.
