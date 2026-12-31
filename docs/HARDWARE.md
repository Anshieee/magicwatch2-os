# Step 1: open the watch and take photos

The goal is only to see the circuit board. **Connect nothing to it and flash nothing
yet.** The photos tell us which chips are on your model and where the debug contacts
might be.

## Before you start

- The watch will not be water resistant afterwards. Treat that as permanent.
- You can tear a ribbon cable or damage the screen and end up with a dead watch.
- There is a lithium battery inside. Run it down first, use plastic tools, and never
  pry against or puncture the battery. If it swells, smells or gets hot, stop.

Tools: Torx T2 driver, Phillips #00 driver, plastic spudger, fine tweezers.

## Opening the back

This follows
[iFixit's guide for the Huawei Watch GT 2 (46 mm)](https://www.ifixit.com/Guide/Huawei+Watch+GT+2+(46+mm)+Motherboard+&+Daughterboard+Replacement/138371).
The MagicWatch 2 is very likely built the same way, but I have not confirmed it for
MNS-B39. Keep the guide's pictures open while you work, and stop if your watch looks
different.

1. Take the watch off the charger and power it down. Remove the band.
2. Remove the four Torx T2 screws from the back.
3. Put the spudger into the middle speaker opening at the top edge and pry up the back
   cover. The clips are tight.
4. **Do not pull the cover off.** A ribbon cable still joins it to the board. Swing it
   open gently.
5. **Stop here and take photos.** The guide goes on to remove shields and boards. Wait
   until we have looked at what is visible.

## Photos to send

- The whole inside, straight on, in bright even light.
- Close-ups, in focus, of any lettering on chips.
- Close-ups of any groups of small round metal pads.

Note which screw and cable went where, so the watch can be reassembled.

## What comes after (not yet)

1. From your photos we decide whether to remove the next layer, and which pads to probe.
2. We find the two debug signals (SWDIO and SWCLK) and ground with a multimeter.
3. With an ST-Link debug probe we **read** the chip's readout protection level.

| Level | Meaning |
|---|---|
| 0 | We can back up the original firmware, then install ours |
| 1 | Installing ours erases the original firmware for good |
| 2 | The debug port is permanently disabled; this route is closed |

On level 1, just attaching a probe blocks the chip's access to its own program until
power is fully removed, so the watch may freeze.

**Never click "unprotect", "mass erase", "full chip erase" or change the RDP option
byte in any programming tool.** Those are the steps that destroy the original firmware.
