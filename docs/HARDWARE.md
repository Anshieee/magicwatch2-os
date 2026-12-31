# Opening the watch

The first hardware step is simply to **see the circuit board and photograph it**. Connect
nothing to it and flash nothing. The photos show which chips a particular model has and
where its debug contacts might be.

> [!WARNING]
> Do this only with a watch you can afford to lose.
>
> - It will not be water resistant afterwards. Treat that as permanent.
> - A torn ribbon cable or a damaged screen can leave the watch dead.
> - There is a lithium battery inside. Run it down first, use plastic tools, and never pry
>   against it or puncture it. If it swells, smells or gets hot, stop.

## Tools

Torx T2 screwdriver, Phillips #00 screwdriver, plastic spudger, fine tweezers.

## Opening the back

Follow the pictures in
[iFixit's guide for the Huawei Watch GT 2 (46 mm)](https://www.ifixit.com/Guide/Huawei+Watch+GT+2+(46+mm)+Motherboard+&+Daughterboard+Replacement/138371).
The MagicWatch 2 is very likely built the same way, but that isn't confirmed. Stop if your
watch looks different.

1. Take the watch off the charger and power it down. Remove the band.
2. Remove the four Torx T2 screws from the back.
3. Put the spudger into the middle speaker opening at the top edge and pry up the back
   cover. The clips are tight.
4. **Don't pull the cover off.** A ribbon cable still joins it to the board. Swing it open
   gently.
5. **Stop here.** The guide goes on to remove shields and boards. That isn't needed yet.

Keep track of which screw went where so you can close it up again.

## Share your photos

[Open an issue](https://github.com/Anshieee/magicwatch2-os/issues) with your watch's model
number (on the watch under Settings, About) and:

- the whole inside, straight on, in bright even light;
- close-ups, in focus, of any lettering on chips;
- close-ups of any groups of small round metal pads.

Photos are public, so leave out anything showing a serial number.

## What comes after

1. From the photos, decide whether to remove the next layer and which pads to probe.
2. Find the two debug signals (SWDIO and SWCLK) and ground with a multimeter.
3. With an ST-Link debug probe, **read** the chip's readout protection level.

| Level | Meaning |
|---|---|
| 0 | The original firmware can be backed up before installing anything |
| 1 | Installing anything erases the original firmware for good |
| 2 | The debug port is permanently disabled, so this route is closed |

On level 1, just attaching a probe blocks the chip's access to its own program until power
is fully removed, so the watch may freeze.

**Never click "unprotect", "mass erase", "full chip erase" or change the RDP option byte in
any programming tool.** Those steps destroy the original firmware.
