/************************************************************************

    translation_catalog.cpp

    Message literals behind the text wrappers, for Qt translation tools
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <QCoreApplication>

// lupdate extracts literal tr()/translate()/QT_TRANSLATE_NOOP calls. The
// *_text and *_presenter modules route every message through a small
// Translate() wrapper so the context is fixed; lupdate cannot see through
// that wrapper. This unreferenced catalog exists only to put those same
// literals (same context, same text) where lupdate can find them. Runtime
// translation still goes through each module's own wrapper.
namespace ddd::gui {
namespace {

[[maybe_unused]] const char* const kCatalogMessage0 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "Synchronising");
[[maybe_unused]] const char* const kCatalogMessage1 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "Verified — no samples lost");
[[maybe_unused]] const char* const kCatalogMessage2 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "Not available — this gateware does not send sequence markers");
[[maybe_unused]] const char* const kCatalogMessage3 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "Broken — samples have been lost");
[[maybe_unused]] const char* const kCatalogMessage4 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "Unknown");
[[maybe_unused]] const char* const kCatalogMessage5 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "Not reported by this gateware");
[[maybe_unused]] const char* const kCatalogMessage6 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "Idle");
[[maybe_unused]] const char* const kCatalogMessage7 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 overflows, %2 samples lost");
[[maybe_unused]] const char* const kCatalogMessage8 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 of %2 words — %3% into the reserve");
[[maybe_unused]] const char* const kCatalogMessage9 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "now %1, peak %2 of %3");
[[maybe_unused]] const char* const kCatalogMessage10 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "Peak %1 of %2 words this reading, %3 since the device was opened.\nA packet is offered at %4 words and taken immediately, so on a capture that is keeping up the peak is that figure plus a word or two on every reading — a peak that stops being constant is the host having been late.\n%5 packets taken since the last reading; %6 overflows and %7 samples lost this run.");
[[maybe_unused]] const char* const kCatalogMessage11 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 MB/s  (%2 Msps)");
[[maybe_unused]] const char* const kCatalogMessage12 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 to %2 of 1023  (%3% of range)");
[[maybe_unused]] const char* const kCatalogMessage13 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 to %2 of 1023  (%3% of range, %4 mV p-p)");
[[maybe_unused]] const char* const kCatalogMessage14 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 s");
[[maybe_unused]] const char* const kCatalogMessage15 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1:%2:%3");
[[maybe_unused]] const char* const kCatalogMessage16 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 GB");
[[maybe_unused]] const char* const kCatalogMessage17 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 MB");
[[maybe_unused]] const char* const kCatalogMessage18 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 %2");
[[maybe_unused]] const char* const kCatalogMessage19 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 ms  (%L2 samples)");
[[maybe_unused]] const char* const kCatalogMessage20 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 of capture  (%2 free)");
[[maybe_unused]] const char* const kCatalogMessage21 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 of %2 buffers  (peak %3)");
[[maybe_unused]] const char* const kCatalogMessage22 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 to %2 of 1023 since the run started");
[[maybe_unused]] const char* const kCatalogMessage23 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 to %2 of 1023 since the run started  (%3 mV p-p)");
[[maybe_unused]] const char* const kCatalogMessage24 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 low, %2 high  (%3 and %4 in the last buffer)");
[[maybe_unused]] const char* const kCatalogMessage25 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 transfers, %2 buffers");
[[maybe_unused]] const char* const kCatalogMessage26 =
    QT_TRANSLATE_NOOP("StatisticsPresenter", "%1 MB");
[[maybe_unused]] const char* const kCatalogMessage27 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The capture stopped.");
[[maybe_unused]] const char* const kCatalogMessage28 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The capture file could not be created.");
[[maybe_unused]] const char* const kCatalogMessage29 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Writing to the capture file failed.");
[[maybe_unused]] const char* const kCatalogMessage30 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "This machine could not write the data as fast as the device produced it, and samples were lost.");
[[maybe_unused]] const char* const kCatalogMessage31 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The connection to the device failed.");
[[maybe_unused]] const char* const kCatalogMessage32 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "A USB transfer failed.");
[[maybe_unused]] const char* const kCatalogMessage33 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "This machine did not keep a read request outstanding, so the device had nowhere to put its data and samples were lost.");
[[maybe_unused]] const char* const kCatalogMessage34 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The kernel's usbfs memory limit is lower than the buffer queue this capture asked for.");
[[maybe_unused]] const char* const kCatalogMessage35 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The device's sequence numbering broke, which means samples were lost. This capture is not bit-perfect.");
[[maybe_unused]] const char* const kCatalogMessage36 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The device's test pattern did not arrive intact, so something in the capture path is corrupting data.");
[[maybe_unused]] const char* const kCatalogMessage37 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The device stopped sending data.");
[[maybe_unused]] const char* const kCatalogMessage38 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The capture failed because of a fault in this application.");
[[maybe_unused]] const char* const kCatalogMessage39 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The capture was stopped immediately, discarding buffered data.");
[[maybe_unused]] const char* const kCatalogMessage40 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "The capture stopped for a reason this application does not recognise.");
[[maybe_unused]] const char* const kCatalogMessage41 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Nothing needs to be done.");
[[maybe_unused]] const char* const kCatalogMessage42 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Check that the destination folder exists, that it is writable, and that the volume is not full. Choosing a different folder in the Capture panel is the quickest way to test this.");
[[maybe_unused]] const char* const kCatalogMessage43 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Check the free space on the destination volume, and that the drive has not been disconnected. If the volume is full, free space or capture to a different drive.");
[[maybe_unused]] const char* const kCatalogMessage44 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Capture to a faster drive, lower the FLAC compression level, or raise the buffer queue size in Settings. The buffer-queue and encoder-backlog figures in the Statistics panel say which of the three is the bottleneck: a backlog that climbs is the encoder, a queue that climbs with no backlog is the disk.");
[[maybe_unused]] const char* const kCatalogMessage45 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Check that the device is plugged in, and that no other application is using it. Unplugging it and plugging it back in resets the device's own state.");
[[maybe_unused]] const char* const kCatalogMessage46 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Try a different USB cable, and a port connected directly to the computer rather than through a hub. A capture needs a USB 3 port to carry 80 MB/s at all.");
[[maybe_unused]] const char* const kCatalogMessage47 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Turn off small transfers in Settings so that fewer, larger requests are outstanding, and close whatever else is competing for the CPU.");
[[maybe_unused]] const char* const kCatalogMessage48 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Repeat the capture. If it happens again, this machine is most likely not keeping up — the same remedies as a buffer overflow apply, starting with a faster drive and a lower compression level.");
[[maybe_unused]] const char* const kCatalogMessage49 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "This is a fault in the hardware or the cabling rather than in the recording. Check the USB cable and the port, then repeat the test capture. A test capture that fails repeatedly is what the capture-integrity procedure in TESTING.md exists to diagnose.");
[[maybe_unused]] const char* const kCatalogMessage50 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Check the USB cable and the device's power, then unplug the device and plug it back in.");
[[maybe_unused]] const char* const kCatalogMessage51 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Please report this, with the contents of the Log panel — run with --debug to record the full diagnostics.");
[[maybe_unused]] const char* const kCatalogMessage52 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Anything already written has been kept. Start the capture again when ready.");
[[maybe_unused]] const char* const kCatalogMessage53 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Please report this, with the contents of the Log panel — a failure this application cannot name is a fault in the application.");
[[maybe_unused]] const char* const kCatalogMessage54 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Raise the kernel's limit, which needs administrator rights:\n\n    sudo sh -c 'echo %1 > /sys/module/usbcore/parameters/usbfs_memory_mb'\n\nThat lasts until the machine is restarted; the project's udev rules set it permanently. Reducing the buffer queue size in Settings works without administrator rights.");
[[maybe_unused]] const char* const kCatalogMessage55 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Capture stopped: %1");
[[maybe_unused]] const char* const kCatalogMessage56 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "What had already been written was finalised and is readable:\n%1");
[[maybe_unused]] const char* const kCatalogMessage57 =
    QT_TRANSLATE_NOOP("CaptureFailurePresenter", "Already taken — this will be “%1”.");
[[maybe_unused]] const char* const kCatalogMessage58 =
    QT_TRANSLATE_NOOP("FirmwareText", "Not reported");
[[maybe_unused]] const char* const kCatalogMessage59 =
    QT_TRANSLATE_NOOP("FirmwareText", "Unknown");
[[maybe_unused]] const char* const kCatalogMessage60 =
    QT_TRANSLATE_NOOP("FirmwareText", " (modified)");
[[maybe_unused]] const char* const kCatalogMessage61 =
    QT_TRANSLATE_NOOP("FirmwareText", "The FPGA did not answer. Its gateware may predate the version register, or it may not be programmed.");
[[maybe_unused]] const char* const kCatalogMessage62 =
    QT_TRANSLATE_NOOP("FirmwareText", "The gateware was built outside a source checkout.");
[[maybe_unused]] const char* const kCatalogMessage63 =
    QT_TRANSLATE_NOOP("FirmwareText", "The gateware implements a newer register map than this application was built against.");
[[maybe_unused]] const char* const kCatalogMessage64 =
    QT_TRANSLATE_NOOP("FirmwareText", "Recovery gateware is running. The device cannot capture until its gateware is reinstalled.");
[[maybe_unused]] const char* const kCatalogMessage65 =
    QT_TRANSLATE_NOOP("FirmwareText", "Not reported");
[[maybe_unused]] const char* const kCatalogMessage66 =
    QT_TRANSLATE_NOOP("FirmwareText", "The firmware did not report a build. That usually means firmware older than the version stamp itself.");
[[maybe_unused]] const char* const kCatalogMessage67 =
    QT_TRANSLATE_NOOP("FirmwareText", "No device is attached, so only this application's own build is known.");
[[maybe_unused]] const char* const kCatalogMessage68 =
    QT_TRANSLATE_NOOP("FirmwareText", "This device is in recovery mode: its firmware is missing, so it reports no versions and cannot capture. It is not damaged — either it has never been programmed, or an update did not finish. Which of the two cannot be told from here, and it decides what programs it: the Update tab repairs a board that was working before, while a board that has never been programmed needs its FPGA configured through a JTAG cable first — Tools ▸ Firmware ▸ Bring up a new or legacy board… does both halves and is correct either way.");
[[maybe_unused]] const char* const kCatalogMessage69 =
    QT_TRANSLATE_NOOP("FirmwareText", "This device is running the original Duplicator firmware, from before the version stamp and the update mechanism. It reports no versions, it cannot capture with this application, and it cannot update itself: its firmware and gateware have to be programmed directly.");
[[maybe_unused]] const char* const kCatalogMessage70 =
    QT_TRANSLATE_NOOP("FirmwareText", "This device is running a programming tool left behind part way through writing its firmware. Unplug it and plug it back in; it will return to recovery mode, and the Update tab can program it from there.");
[[maybe_unused]] const char* const kCatalogMessage71 =
    QT_TRANSLATE_NOOP("FirmwareText", "Not every part of the device reported which build it is running, so the two cannot be compared. Capture works normally either way; updating the device when convenient is what makes this dialog able to answer the question.");
[[maybe_unused]] const char* const kCatalogMessage72 =
    QT_TRANSLATE_NOOP("FirmwareText", "The firmware and the gateware came from the same build, which is what a device update installs. The application is released separately and is not expected to match them.");
[[maybe_unused]] const char* const kCatalogMessage73 =
    QT_TRANSLATE_NOOP("FirmwareText", "The firmware and the gateware came from different builds. They are installed together from one update, so this usually means an update that did not finish, or one half programmed by hand. Capture will work normally; installing the latest update is what puts them back in step.");
[[maybe_unused]] const char* const kCatalogMessage74 =
    QT_TRANSLATE_NOOP("FirmwareText", "No device attached");
[[maybe_unused]] const char* const kCatalogMessage75 =
    QT_TRANSLATE_NOOP("FirmwareText", "Application");
[[maybe_unused]] const char* const kCatalogMessage76 =
    QT_TRANSLATE_NOOP("FirmwareText", "FX3 firmware");
[[maybe_unused]] const char* const kCatalogMessage77 =
    QT_TRANSLATE_NOOP("FirmwareText", "None installed");
[[maybe_unused]] const char* const kCatalogMessage78 =
    QT_TRANSLATE_NOOP("FirmwareText", "FPGA gateware");
[[maybe_unused]] const char* const kCatalogMessage79 =
    QT_TRANSLATE_NOOP("FirmwareText", "Cannot be read");
[[maybe_unused]] const char* const kCatalogMessage80 =
    QT_TRANSLATE_NOOP("FirmwareText", "Firmware versions");
[[maybe_unused]] const char* const kCatalogMessage81 =
    QT_TRANSLATE_NOOP("FirmwareText", "All three are the commit each was built from. The FX3 firmware and the FPGA gateware are installed together and come from one commit, so they match on a consistent device. The application is released separately and is not expected to match them.");
[[maybe_unused]] const char* const kCatalogMessage82 =
    QT_TRANSLATE_NOOP("BringUpText", "Unplug <b>both</b> USB cables — the kit's USB 3.0 cable and the DE0-Nano's mini-USB. Either one on its own keeps the unit powered, so pulling only one changes nothing while the board stays lit and looks perfectly normal.");
[[maybe_unused]] const char* const kCatalogMessage83 =
    QT_TRANSLATE_NOOP("BringUpText", "%1 seconds");
[[maybe_unused]] const char* const kCatalogMessage84 =
    QT_TRANSLATE_NOOP("BringUpText", "%1 minutes");
[[maybe_unused]] const char* const kCatalogMessage85 =
    QT_TRANSLATE_NOOP("BringUpText", "1 of 8");
[[maybe_unused]] const char* const kCatalogMessage86 =
    QT_TRANSLATE_NOOP("BringUpText", "2 of 8");
[[maybe_unused]] const char* const kCatalogMessage87 =
    QT_TRANSLATE_NOOP("BringUpText", "3 of 8");
[[maybe_unused]] const char* const kCatalogMessage88 =
    QT_TRANSLATE_NOOP("BringUpText", "4 of 8");
[[maybe_unused]] const char* const kCatalogMessage89 =
    QT_TRANSLATE_NOOP("BringUpText", "5 of 8");
[[maybe_unused]] const char* const kCatalogMessage90 =
    QT_TRANSLATE_NOOP("BringUpText", "6 of 8");
[[maybe_unused]] const char* const kCatalogMessage91 =
    QT_TRANSLATE_NOOP("BringUpText", "7 of 8");
[[maybe_unused]] const char* const kCatalogMessage92 =
    QT_TRANSLATE_NOOP("BringUpText", "8 of 8");
[[maybe_unused]] const char* const kCatalogMessage93 =
    QT_TRANSLATE_NOOP("BringUpText", "What this does, and what it will ask of you");
[[maybe_unused]] const char* const kCatalogMessage94 =
    QT_TRANSLATE_NOOP("BringUpText", "Both boards, and jumper J4");
[[maybe_unused]] const char* const kCatalogMessage95 =
    QT_TRANSLATE_NOOP("BringUpText", "The update file");
[[maybe_unused]] const char* const kCatalogMessage96 =
    QT_TRANSLATE_NOOP("BringUpText", "Load the gateware into the FPGA");
[[maybe_unused]] const char* const kCatalogMessage97 =
    QT_TRANSLATE_NOOP("BringUpText", "Program the board");
[[maybe_unused]] const char* const kCatalogMessage98 =
    QT_TRANSLATE_NOOP("BringUpText", "Remove jumper J4");
[[maybe_unused]] const char* const kCatalogMessage99 =
    QT_TRANSLATE_NOOP("BringUpText", "Power cycle");
[[maybe_unused]] const char* const kCatalogMessage100 =
    QT_TRANSLATE_NOOP("BringUpText", "What the device is running now");
[[maybe_unused]] const char* const kCatalogMessage101 =
    QT_TRANSLATE_NOOP("BringUpText", "<p>This programs a Domesday Duplicator completely — the FX3's firmware, and both images in the FPGA's configuration flash. At the end the board is ready to capture, and there is nothing to do afterwards.</p><p><b>Have these ready before you start:</b></p><ul><li>the unit <b>out of its enclosure</b> — the DE0-Nano's mini-USB connector cannot be reached with the case on;</li><li><b>both cables connected</b>, the kit's USB 3.0 cable and the DE0-Nano's mini-USB, and left connected throughout;</li><li>a <b>jumper</b> for the FX3's two-pin PMODE header — needed whatever the board is running, including one that has never been programmed;</li><li>an <b>update file</b> — this application normally carries one, and step 3 says so if it does not.</li></ul><p><b>You will be asked to:</b> fit a jumper, unplug both cables and reconnect them, press two buttons, remove the jumper, unplug both cables and reconnect them once more, and take the mini-USB off at the end. Nothing physical is asked for twice.</p><p><b>It does not matter what the board is running now</b>, and running this twice is harmless.</p>");
[[maybe_unused]] const char* const kCatalogMessage102 =
    QT_TRANSLATE_NOOP("BringUpText", "About five minutes, most of it spent writing and checking the three images.");
[[maybe_unused]] const char* const kCatalogMessage103 =
    QT_TRANSLATE_NOOP("BringUpText", "Waiting for");
[[maybe_unused]] const char* const kCatalogMessage104 =
    QT_TRANSLATE_NOOP("BringUpText", "All done.");
[[maybe_unused]] const char* const kCatalogMessage105 =
    QT_TRANSLATE_NOOP("BringUpText", "Click “Next ›” to continue.");
[[maybe_unused]] const char* const kCatalogMessage106 =
    QT_TRANSLATE_NOOP("BringUpText", "<p>%1 means that board is ready. %2 means it is there and the steps above have still to be done to it — and <b>not</b> that anything is wrong with it. %3 is something to put right before going on.</p>");
[[maybe_unused]] const char* const kCatalogMessage107 =
    QT_TRANSLATE_NOOP("BringUpText", "FX3 board (SuperSpeed Explorer Kit)");
[[maybe_unused]] const char* const kCatalogMessage108 =
    QT_TRANSLATE_NOOP("BringUpText", " (%1)");
[[maybe_unused]] const char* const kCatalogMessage109 =
    QT_TRANSLATE_NOOP("BringUpText", "In its boot ROM after restarting, which is where the rest of this needs it and what says jumper J4 is fitted.");
[[maybe_unused]] const char* const kCatalogMessage110 =
    QT_TRANSLATE_NOOP("BringUpText", "Waiting in its boot ROM, which is where this needs it — most likely a newly built kit, whose EEPROM is empty. <b>Fit the jumper and pull both cables anyway:</b> an empty board comes up here whether or not one is fitted, and without it the board would leave the boot ROM part way through the programming. This row ticks when the board has been seen to go away and come back.");
[[maybe_unused]] const char* const kCatalogMessage111 =
    QT_TRANSLATE_NOOP("BringUpText", "Running this application's own firmware%1, so this board does not need bringing up. If you only want to update it, close this and use <b>Tools ▸ Firmware ▸ Update firmware…</b> instead, which needs no cables moved and no case opened. Carrying on here is safe and reprograms everything — fit jumper J4 and pull both cables, as above, and it will come back in its boot ROM.");
[[maybe_unused]] const char* const kCatalogMessage112 =
    QT_TRANSLATE_NOOP("BringUpText", "Running Duplicator firmware%1 whose protocol this build of the application does not know, most likely newer than it. Bring-up replaces it with the firmware from the file you choose, so this is safe to carry on with — fit jumper J4 and pull both cables, as above.");
[[maybe_unused]] const char* const kCatalogMessage113 =
    QT_TRANSLATE_NOOP("BringUpText", "Running the <b>original</b> Duplicator firmware — the one from before this application existed, enumerating as 1d50:603b. This is exactly what this wizard is for. Fit jumper J4 and pull both cables, as above, and it will come back in its boot ROM as 04b4:00f3.");
[[maybe_unused]] const char* const kCatalogMessage114 =
    QT_TRANSLATE_NOOP("BringUpText", "Running the Cypress secondary loader, left in memory by a programming session that did not finish. Unplug both USB cables, wait a moment and reconnect them.");
[[maybe_unused]] const char* const kCatalogMessage115 =
    QT_TRANSLATE_NOOP("BringUpText", "The kit's debug serial port is answering, so the board has power — but nothing is answering on the USB 3.0 link. Check that cable, and that it is in a USB 3.0 socket.");
[[maybe_unused]] const char* const kCatalogMessage116 =
    QT_TRANSLATE_NOOP("BringUpText", "Nothing found. Connect the kit's USB 3.0 cable, fit jumper J4 and pull both cables, as above. <b>On Windows a board running firmware is invisible here until the jumper is fitted</b>: the application sees only devices whose USB identifier is bound to WinUSB, and a board running the original firmware presents 1d50:603b, which nothing binds — the boot ROM's 04b4:00f3 is the identifier to bind, and the jumper is what produces it. On Linux, check that the device rules are installed (fx3/programmer/configs/70-domesday-duplicator.rules).");
[[maybe_unused]] const char* const kCatalogMessage117 =
    QT_TRANSLATE_NOOP("BringUpText", "FPGA board (DE0-Nano, on-board USB-Blaster)");
[[maybe_unused]] const char* const kCatalogMessage118 =
    QT_TRANSLATE_NOOP("BringUpText", "Found and opened.");
[[maybe_unused]] const char* const kCatalogMessage119 =
    QT_TRANSLATE_NOOP("BringUpText", "A USB-Blaster is attached but could not be opened. On Linux this is the udev rules (fx3/programmer/configs/70-domesday-duplicator.rules); on Windows it is the driver binding. Quartus's own jtagd holds the cable open whenever it is running.");
[[maybe_unused]] const char* const kCatalogMessage120 =
    QT_TRANSLATE_NOOP("BringUpText", "Nothing found on the DE0-Nano's mini-USB connector. The commonest cause is a charge-only cable, which carries power and no data — and the board will be lit either way, because the USB 3.0 cable is powering it. Try a cable you know carries data, then check the connector itself.");
[[maybe_unused]] const char* const kCatalogMessage121 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>1. Fit jumper J4</b> on the FX3 board — the two-pin <tt>PMODE</tt> header, photographed at the foot of this page. <b>Fit it whatever the board is running</b>, including one already reported below as waiting in its boot ROM. A board whose EEPROM has never been written comes up there with or without the jumper — and one that got there without it leaves again at the first restart, part way through the writing, which is where the bring-up fails. The jumper is what makes the boot ROM the place the board comes back to every time.</p><p><b>2. </b>");
[[maybe_unused]] const char* const kCatalogMessage122 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>3. Plug both back in</b> — the kit's USB 3.0 cable and the DE0-Nano's mini-USB — and leave both connected until the end.</p><p>The jumper only takes effect when the board boots, and the unit does not boot while either cable is still feeding it — which is why both have to come out. What this page then waits for is the FX3 back in its <b>boot ROM</b>, which is the one state the rest of this can work from, and reached the same way from a bare kit, a legacy unit and a board that already works.</p><p>Each board is <b>opened</b> here rather than merely noticed, so that a permissions problem turns up now rather than in the middle of writing a flash.</p>");
[[maybe_unused]] const char* const kCatalogMessage123 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>Remove jumper J4</b> from the FX3 board — the same header as before, bare this time, as shown below.</p><p><b>Do not unplug anything yet.</b> There is one power cycle on the next page and it does everything.</p>");
[[maybe_unused]] const char* const kCatalogMessage124 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>1. </b>");
[[maybe_unused]] const char* const kCatalogMessage125 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>2. Wait a couple of seconds.</b></p><p><b>3. Plug both back in.</b></p><p>This is what makes the three images you have just written the running ones: the FX3 re-reads where it boots from, and the FPGA loads the factory image, which hands over to the application image beside it.</p>");
[[maybe_unused]] const char* const kCatalogMessage126 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>Did both cables come out?</b> That is nearly always what this is. Either cable on its own keeps the unit powered, so if one stayed in, nothing rebooted — and the board will have looked exactly as it should throughout.</p><p>Unplug both, count to three, and reconnect them.</p><p>If it still does not come back: the jumper may still be fitted, which would leave the FX3 waiting in its boot ROM. Nothing here is damaged, and this wizard can simply be run again.</p>");
[[maybe_unused]] const char* const kCatalogMessage127 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>The board went away and has not come back.</b> Both cables came out — that much was seen — so what is left is one of them not being back in.</p><p><b>Plug both cables in again</b>, and check the USB 3.0 one is properly seated and in a USB 3.0 socket. Nothing here is damaged.</p>");
[[maybe_unused]] const char* const kCatalogMessage128 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>The board has come back in its boot ROM</b> rather than running its own firmware, and there is only one thing that does that: <b>jumper J4 is still fitted</b>.</p><p>Go back a page, take it off, then unplug both cables and reconnect them. Nothing is wrong with what has been written.</p>");
[[maybe_unused]] const char* const kCatalogMessage129 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>The board did not lose power.</b> It is running its new firmware, but its FPGA is still holding the gateware that was loaded over the mini-USB cable earlier — which only happens if the board stayed alive throughout.</p><p><b>Almost certainly only one cable came out.</b> Either one on its own keeps the unit powered, so pulling just the USB 3.0 cable makes the board disappear and come back while never restarting.</p><p>Unplug <b>both</b> — the kit's USB 3.0 cable and the DE0-Nano's mini-USB — count to three, and reconnect them.</p>");
[[maybe_unused]] const char* const kCatalogMessage130 =
    QT_TRANSLATE_NOOP("BringUpText", "The DE0-Nano's mini-USB connector, underneath the FX3 kit. This is the one that has to be connected as well.");
[[maybe_unused]] const char* const kCatalogMessage131 =
    QT_TRANSLATE_NOOP("BringUpText", "Jumper J4 fitted — the USB-boot position.");
[[maybe_unused]] const char* const kCatalogMessage132 =
    QT_TRANSLATE_NOOP("BringUpText", "Jumper J4 removed — the EEPROM-boot position.");
[[maybe_unused]] const char* const kCatalogMessage133 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>Press “Load the gateware” below.</b> It plays the gateware into the FPGA through the DE0-Nano's own USB-Blaster. Expect it to take about %1.</p><p><b>Nothing is written to the board by this step.</b> The FPGA holds the gateware in memory only. It is what gives the next step a way to reach the flash.</p><p>Leave both cables connected, and leave the jumper alone. The FX3 stays in its boot ROM throughout, which is why this comes before the firmware rather than after it.</p>");
[[maybe_unused]] const char* const kCatalogMessage134 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>Press “Program the board” below.</b> It writes three things, in this order:</p><ul><li>the FX3's own <b>EEPROM</b>;</li><li>the FPGA's <b>factory image</b>, which is what the board falls back to;</li><li>the FPGA's <b>application image</b>, which is what it captures with.</li></ul><p><b>Expect the programming to take about %1.</b> Leave both cables connected and leave the jumper alone. The writing pauses every few seconds while a block of flash is erased, which is normal.</p><p>Nothing restarts at the end — the power cycle two pages from now is what starts all three images at once.</p>");
[[maybe_unused]] const char* const kCatalogMessage135 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>This application carries an update file</b>, published with the firmware release it was built beside, and it has been chosen for you.</p><p>Its signature and every payload's digest have been checked here, exactly as a downloaded one would be — arriving with the application is not a reason to trust a file. Choose a different one below only if you have a newer release.</p>");
[[maybe_unused]] const char* const kCatalogMessage136 =
    QT_TRANSLATE_NOOP("BringUpText", "<p>Using the file you chose. The one that came with this application is still there — <b>Use the bundled file</b> goes back to it.</p>");
[[maybe_unused]] const char* const kCatalogMessage137 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>The update file that came with this application could not be used</b>, and what is wrong with it is below.</p><p>Nothing here can repair it — a file is either intact and signed or it is not. Download <code>domesday-duplicator-update-&lt;version&gt;.dddfw</code> from the firmware release page and choose it below.</p>");
[[maybe_unused]] const char* const kCatalogMessage138 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>This build carries no update file</b>, so there is one thing to fetch before starting: download <code>domesday-duplicator-update-&lt;version&gt;.dddfw</code> from the firmware release page and choose it below.</p><p>Do that on a machine with a network if this one has none — the file is all that is needed, and nothing else in this procedure goes near the internet.</p>");
[[maybe_unused]] const char* const kCatalogMessage139 =
    QT_TRANSLATE_NOOP("BringUpText", "Version %1 (%2)");
[[maybe_unused]] const char* const kCatalogMessage140 =
    QT_TRANSLATE_NOOP("BringUpText", "FX3 firmware");
[[maybe_unused]] const char* const kCatalogMessage141 =
    QT_TRANSLATE_NOOP("BringUpText", "FPGA gateware as JTAG vectors");
[[maybe_unused]] const char* const kCatalogMessage142 =
    QT_TRANSLATE_NOOP("BringUpText", "factory image");
[[maybe_unused]] const char* const kCatalogMessage143 =
    QT_TRANSLATE_NOOP("BringUpText", "application gateware");
[[maybe_unused]] const char* const kCatalogMessage144 =
    QT_TRANSLATE_NOOP("BringUpText", "Carries: %1");
[[maybe_unused]] const char* const kCatalogMessage145 =
    QT_TRANSLATE_NOOP("BringUpText", ", ");
[[maybe_unused]] const char* const kCatalogMessage146 =
    QT_TRANSLATE_NOOP("BringUpText", "the FX3 firmware");
[[maybe_unused]] const char* const kCatalogMessage147 =
    QT_TRANSLATE_NOOP("BringUpText", "the gateware as JTAG vectors");
[[maybe_unused]] const char* const kCatalogMessage148 =
    QT_TRANSLATE_NOOP("BringUpText", "the factory image");
[[maybe_unused]] const char* const kCatalogMessage149 =
    QT_TRANSLATE_NOOP("BringUpText", "the application gateware");
[[maybe_unused]] const char* const kCatalogMessage150 =
    QT_TRANSLATE_NOOP("BringUpText", "This file cannot bring a board up: it is missing %1. An update file from the firmware release page carries all four.");
[[maybe_unused]] const char* const kCatalogMessage151 =
    QT_TRANSLATE_NOOP("BringUpText", ", ");
[[maybe_unused]] const char* const kCatalogMessage152 =
    QT_TRANSLATE_NOOP("BringUpText", "The Duplicator's own firmware is running");
[[maybe_unused]] const char* const kCatalogMessage153 =
    QT_TRANSLATE_NOOP("BringUpText", "It speaks a protocol this build knows");
[[maybe_unused]] const char* const kCatalogMessage154 =
    QT_TRANSLATE_NOOP("BringUpText", "Its firmware is the build this file carries (%1)");
[[maybe_unused]] const char* const kCatalogMessage155 =
    QT_TRANSLATE_NOOP("BringUpText", "Its FPGA is answering, on the application gateware");
[[maybe_unused]] const char* const kCatalogMessage156 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>All done. Bring-up complete.</b> The device is running the firmware and gateware from the file you chose, and it is ready to capture. There is nothing else to do.</p><p><b>Unplug the DE0-Nano's mini-USB cable, put the case back on and click Close.</b> The mini-USB was only ever the way in to a board that could not yet be reached over USB 3.0, and nothing from here on uses it. Leave the kit's USB 3.0 cable where it is — that is the one you capture through.</p><p>From now on this board updates itself: <b>Tools ▸ Firmware ▸ Update firmware…</b>, with no cables moved and no case opened.</p>");
[[maybe_unused]] const char* const kCatalogMessage157 =
    QT_TRANSLATE_NOOP("BringUpText", "<p>The programming steps finished, but not everything could be confirmed by reading the device back. Nothing is damaged, and nothing is half-written: every image was written and checked before this page.</p><p><b>Unplug both USB cables, reconnect them, and run this wizard again.</b> It is safe to run as many times as you like.</p>");
[[maybe_unused]] const char* const kCatalogMessage158 =
    QT_TRANSLATE_NOOP("BringUpText", "<p><b>Nothing here can be broken by stopping part way.</b> The FX3 can always be reached again by fitting jumper J4, and the FPGA can always be reached again through the USB-Blaster. Every step of this can simply be run again from the beginning.</p>");
[[maybe_unused]] const char* const kCatalogMessage159 =
    QT_TRANSLATE_NOOP("BringUpText", "<p>Stopped. Nothing is damaged — a partly written flash is not a broken one, and the board reads from it only after a power cycle.</p><p>Run this wizard again from the beginning when you are ready.</p>");
[[maybe_unused]] const char* const kCatalogMessage160 =
    QT_TRANSLATE_NOOP("UpdateText", "Not reported");
[[maybe_unused]] const char* const kCatalogMessage161 =
    QT_TRANSLATE_NOOP("UpdateText", "Application");
[[maybe_unused]] const char* const kCatalogMessage162 =
    QT_TRANSLATE_NOOP("UpdateText", "Firmware");
[[maybe_unused]] const char* const kCatalogMessage163 =
    QT_TRANSLATE_NOOP("UpdateText", "No device attached");
[[maybe_unused]] const char* const kCatalogMessage164 =
    QT_TRANSLATE_NOOP("UpdateText", "None installed");
[[maybe_unused]] const char* const kCatalogMessage165 =
    QT_TRANSLATE_NOOP("UpdateText", "Gateware");
[[maybe_unused]] const char* const kCatalogMessage166 =
    QT_TRANSLATE_NOOP("UpdateText", "No device attached");
[[maybe_unused]] const char* const kCatalogMessage167 =
    QT_TRANSLATE_NOOP("UpdateText", "Cannot be read");
[[maybe_unused]] const char* const kCatalogMessage168 =
    QT_TRANSLATE_NOOP("UpdateText", "Recovery gateware");
[[maybe_unused]] const char* const kCatalogMessage169 =
    QT_TRANSLATE_NOOP("UpdateText", "Unknown");
[[maybe_unused]] const char* const kCatalogMessage170 =
    QT_TRANSLATE_NOOP("UpdateText", "Part");
[[maybe_unused]] const char* const kCatalogMessage171 =
    QT_TRANSLATE_NOOP("UpdateText", "Installed");
[[maybe_unused]] const char* const kCatalogMessage172 =
    QT_TRANSLATE_NOOP("UpdateText", "In this update");
[[maybe_unused]] const char* const kCatalogMessage173 =
    QT_TRANSLATE_NOOP("UpdateText", "—");
[[maybe_unused]] const char* const kCatalogMessage174 =
    QT_TRANSLATE_NOOP("UpdateText", "Checking the update");
[[maybe_unused]] const char* const kCatalogMessage175 =
    QT_TRANSLATE_NOOP("UpdateText", "Starting the device up");
[[maybe_unused]] const char* const kCatalogMessage176 =
    QT_TRANSLATE_NOOP("UpdateText", "Sending the update to the device");
[[maybe_unused]] const char* const kCatalogMessage177 =
    QT_TRANSLATE_NOOP("UpdateText", "The device is writing the update");
[[maybe_unused]] const char* const kCatalogMessage178 =
    QT_TRANSLATE_NOOP("UpdateText", "The device is checking what it wrote");
[[maybe_unused]] const char* const kCatalogMessage179 =
    QT_TRANSLATE_NOOP("UpdateText", "Restarting the device");
[[maybe_unused]] const char* const kCatalogMessage180 =
    QT_TRANSLATE_NOOP("UpdateText", "Confirming the new version");
[[maybe_unused]] const char* const kCatalogMessage181 =
    QT_TRANSLATE_NOOP("UpdateText", "Update complete");
[[maybe_unused]] const char* const kCatalogMessage182 =
    QT_TRANSLATE_NOOP("UpdateText", "The update did not finish");
[[maybe_unused]] const char* const kCatalogMessage183 =
    QT_TRANSLATE_NOOP("UpdateText", "Working");
[[maybe_unused]] const char* const kCatalogMessage184 =
    QT_TRANSLATE_NOOP("UpdateText", "Sending the gateware to the device");
[[maybe_unused]] const char* const kCatalogMessage185 =
    QT_TRANSLATE_NOOP("UpdateText", "Sending the firmware to the device");
[[maybe_unused]] const char* const kCatalogMessage186 =
    QT_TRANSLATE_NOOP("UpdateText", "The device is writing the gateware");
[[maybe_unused]] const char* const kCatalogMessage187 =
    QT_TRANSLATE_NOOP("UpdateText", "The device is writing the firmware");
[[maybe_unused]] const char* const kCatalogMessage188 =
    QT_TRANSLATE_NOOP("UpdateText", "The device is checking the gateware it wrote");
[[maybe_unused]] const char* const kCatalogMessage189 =
    QT_TRANSLATE_NOOP("UpdateText", "The device is checking the firmware it wrote");
[[maybe_unused]] const char* const kCatalogMessage190 =
    QT_TRANSLATE_NOOP("UpdateText", "a few seconds");
[[maybe_unused]] const char* const kCatalogMessage191 =
    QT_TRANSLATE_NOOP("UpdateText", "about %1 seconds");
[[maybe_unused]] const char* const kCatalogMessage192 =
    QT_TRANSLATE_NOOP("UpdateText", "about a minute");
[[maybe_unused]] const char* const kCatalogMessage193 =
    QT_TRANSLATE_NOOP("UpdateText", "about %1 minutes");
[[maybe_unused]] const char* const kCatalogMessage194 =
    QT_TRANSLATE_NOOP("UpdateText", "Leave the device plugged in and powered.");
[[maybe_unused]] const char* const kCatalogMessage195 =
    QT_TRANSLATE_NOOP("UpdateText", "Update %1");
[[maybe_unused]] const char* const kCatalogMessage196 =
    QT_TRANSLATE_NOOP("UpdateText", "firmware");
[[maybe_unused]] const char* const kCatalogMessage197 =
    QT_TRANSLATE_NOOP("UpdateText", "gateware");
[[maybe_unused]] const char* const kCatalogMessage198 =
    QT_TRANSLATE_NOOP("UpdateText", "Contains: %1");
[[maybe_unused]] const char* const kCatalogMessage199 =
    QT_TRANSLATE_NOOP("UpdateText", "This is a development update. Its signature proves the file is well formed and proves nothing about where it came from, because its signing key is public. Only install it if you made it or you know who did.");
[[maybe_unused]] const char* const kCatalogMessage200 =
    QT_TRANSLATE_NOOP("UpdateText", "Your device now reports firmware %1");
[[maybe_unused]] const char* const kCatalogMessage201 =
    QT_TRANSLATE_NOOP("UpdateText", " and gateware %1");
[[maybe_unused]] const char* const kCatalogMessage202 =
    QT_TRANSLATE_NOOP("UpdateText", " — update complete.");
[[maybe_unused]] const char* const kCatalogMessage203 =
    QT_TRANSLATE_NOOP("UpdateText", "Your device is not damaged. An update that stops part way leaves it either as it was or in recovery mode, and this window can repair it either way.");
[[maybe_unused]] const char* const kCatalogMessage204 =
    QT_TRANSLATE_NOOP("UpdateText", "<b>This device is in recovery mode.</b> Its firmware is missing, which means either that it has never been programmed or that an update did not finish. Either way it is not damaged. Nothing here can tell which, because reaching the FPGA needs firmware that is not running: if this board was working before, choosing an update file below will repair it; if it is new, or you are not sure, use Tools ▸ Firmware ▸ Bring up a new or legacy board… instead.");
[[maybe_unused]] const char* const kCatalogMessage205 =
    QT_TRANSLATE_NOOP("UpdateText", "<b>This device is running a programming tool.</b> Something left it there part way through writing its firmware. Unplug it, plug it back in, and it will return to recovery mode, where this window can program it.");
[[maybe_unused]] const char* const kCatalogMessage206 =
    QT_TRANSLATE_NOOP("UpdateText", "<b>This device is running the original Duplicator firmware.</b> It works, but it predates the update mechanism, so it has no way to receive an update and this window cannot program it. Its firmware and gateware have to be programmed directly before this application can use it.");
[[maybe_unused]] const char* const kCatalogMessage207 =
    QT_TRANSLATE_NOOP("UpdateText", "<b>This device is running its recovery gateware.</b> Its FPGA holds a small resident image that cannot capture, which is what it falls back to when a gateware update does not finish. The device is not damaged, and choosing an update file below will reinstall the gateware.");
[[maybe_unused]] const char* const kCatalogMessage208 =
    QT_TRANSLATE_NOOP("UpdateText", "Cannot be programmed from here");
[[maybe_unused]] const char* const kCatalogMessage209 =
    QT_TRANSLATE_NOOP("UpdateText", "Program this device");
[[maybe_unused]] const char* const kCatalogMessage210 =
    QT_TRANSLATE_NOOP("UpdateText", "Reinstall gateware");
[[maybe_unused]] const char* const kCatalogMessage211 =
    QT_TRANSLATE_NOOP("UpdateText", "Update");
[[maybe_unused]] const char* const kCatalogMessage212 =
    QT_TRANSLATE_NOOP("UpdateText", " — recovery mode, no firmware installed");
[[maybe_unused]] const char* const kCatalogMessage213 =
    QT_TRANSLATE_NOOP("UpdateText", " — running a programming tool; unplug and reconnect");
[[maybe_unused]] const char* const kCatalogMessage214 =
    QT_TRANSLATE_NOOP("UpdateText", " — original firmware, too old for this application");
[[maybe_unused]] const char* const kCatalogMessage215 =
    QT_TRANSLATE_NOOP("UpdateSteps", "Check the update file");
[[maybe_unused]] const char* const kCatalogMessage216 =
    QT_TRANSLATE_NOOP("UpdateSteps", "Start the device up");
[[maybe_unused]] const char* const kCatalogMessage217 =
    QT_TRANSLATE_NOOP("UpdateSteps", "Install the firmware");
[[maybe_unused]] const char* const kCatalogMessage218 =
    QT_TRANSLATE_NOOP("UpdateSteps", "Install the gateware");
[[maybe_unused]] const char* const kCatalogMessage219 =
    QT_TRANSLATE_NOOP("UpdateSteps", "Restart the device");
[[maybe_unused]] const char* const kCatalogMessage220 =
    QT_TRANSLATE_NOOP("UpdateSteps", "Confirm the new version");
[[maybe_unused]] const char* const kCatalogMessage221 =
    QT_TRANSLATE_NOOP("UpdateSteps", "Working");

}  // namespace
}  // namespace ddd::gui
