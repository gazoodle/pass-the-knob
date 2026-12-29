# Backlog

Planned and found work that nobody has started. `docs/user-feedback-2026-12-15.md` is the
work list from the owner's play of 2026-12-15, and items here that it covers point to its
sections. Remove an item when it is done.

## Before a knob leaves the house

- **Battery life is mandatory before handout** (owner, 2026-12-15, feedback section 5e).
  See the [bench readings and factory icon thresholds](docs/battery-bench.md).
  Do not hand out a knob until the changes below have been tested on battery and the
  results recorded. Aim for three hours of continuous Trivia on 600 mAh and four hours
  on the supplied 800 mAh cell. These are estimates. Record any shortfall for review.
  - Keep the S3's player network and the TV working. Leave the second ESP32's update
    access point off during play. Start it on request for maintenance and retain a way
    to recover it if the serial link fails. Check updates through the S3 and Bluetooth
    controller pairing and reconnection with the second access point off.
  - Default to 50% backlight on battery and respect the player's brightness choice.
    Keep the countdown taps. Let the knob sleep between sessions and test waking it.
    A quiet dial during a game on phones is still in use.
  - Check the charger and its status signals against the schematic. Check GPIO 1
    against a meter with a cell fitted. Without one it has read 4.6 to 4.8 V.
    Verify the assumed divider in `os/main/battery.cpp`, check the bars' bands and
    the window of readings against a measured discharge curve, and check the low-voltage update limit.
    Warn on the dial and the marshal's phone in time to plug in and carry on playing.
  - The switch-off at 3.2 V (2026-12-22, `rest()` in `os/main/board.cpp`) puts only the S3
    to sleep. The second chip stays on and goes on drawing from the cell: have the S3 tell
    it to sleep too, and measure what the knob draws asleep. Try the switch-off on a knob:
    that the screen stays dark, and that the switch brings it back.
  - Measure average battery current waiting for players, playing Trivia with six
    phones and a TV at full brightness, then at 50%, then with the second access
    point off, and finally asleep. Compare dimmed idle with sleep. Time a full
    play session from full charge to warning and safe shutdown on each cell size.
    Record the firmware versions, settings, currents and runtimes in the repo.

- **The owner's knob runs a development build** (`CONFIG_KNOB_DEV=y` in
  `os/sdkconfig.defaults`): its settings, its update and its pack fetch need no key, and it
  fetches over plain HTTP. A knob that leaves the house takes a release build
  (`tools/release build`), never that one.
- **The owner's knob has run a release build since 2026-12-17** (`os/sdkconfig.release`,
  `os/esp32/sdkconfig.release`; Knob OS 2026.12.1-b17 and the second chip's 2026.12.1-b3,
  both sent over Wi-Fi while it was still a development build). `tools/push` no longer
  reaches it: a development build goes back on by USB, or from `/config` with the key.
  Tried from the computer that day: `/card` is gone, a change to `/config` and an update
  from it are refused without the key, the plain HTTP release address is refused in words,
  and the second chip has no Wi-Fi, answers for its log and what it is, and is passed
  nothing else. That refusal left the knob with nowhere to fetch from, the stand-in being
  plain HTTP, so from Knob OS 2026.12.1-b18 a plain HTTP address at 10.x is fetched from
  (owner, 2026-12-17). b18 went on over USB, and at a restart found "the knob's pages and 10
  games" at the stand-in, which `tools/release` now makes from the release builds. The
  owner then installed b19, the console's pages and ten games from it on the knob, which
  restarted into b19 with no crash. Still to try:
  - The look for an update when the About page is held, on a release build.
  - Settings, an update and a pack fetch with the key from the settings code.
  - Controllers pairing on the second chip's release build, and its firmware replaced by an
    update from a release.
  - The flasher (`tools/flasher/`) doing the whole job on a knob. On 2026-12-18 every step
    ran on the owner's knob, on a Mac and in Ubuntu in a virtual machine, but never in one
    run from a knob as Waveshare ships it: do that before a knob goes to anyone. Putting a
    backup back worked (owner, 2026-12-19): the third knob, set up from release 2026.12.2
    with its backup taken first, was put back by the flasher and runs Waveshare's firmware
    again. One run from a knob as shipped on 2026.12.3, with no fault part way, is still
    owed. The second
    chip failed in the virtual machine at 460800 baud, and the slowing down that answers it
    has not met a port that loses data. The erase shows no progress, which needs Knob OS to
    say something as it deletes. Since it was split into a package, which a release carries
    as `flasher.zip`, it has run on Windows 11 on ARM in a virtual machine (2026-12-18): the
    launcher, the main chip and the card worked, the card filling at 0.7 MB a second. When
    the card was done and the knob restarted, it went round restarting. That was Knob OS
    2026.12.2, on a Mac too: ESP-IDF's driver for the USB serial port, installed in normal
    running to hear the flasher, set off the interrupt watchdog at every start, and with
    that past, the link's ping task overflowed its stack logging through it. 2026.12.3 has
    no driver there and looks at the port's buffer four times a second (`listen()` in
    `os/main/cable.cpp`), and 2026.12.2 was made a prerelease so no knob takes it. Why the
    interrupt ran away wasn't found: it went when two lines were printed before it. One
    thing on Windows is open: the second chip has no port without a driver: its bridge is a WCH CH340 (1a86:7523),
    which a Mac and Ubuntu have built in and Windows hasn't. Whether WCH's driver, CH341SER,
    works on Windows on ARM wasn't tried. `flash.sh` has not been run since the change to it.
    Its output is drawn by Rich since 2026-12-19 (`flasher/speak.py`): a heading for each
    step, one bar with the time left, a spinner for a wait. The card's steps ran against a
    made-up knob and the chips' bars against esptool's progress calls alone: no knob has
    been flashed with it, nor has it been seen in a Windows console.
  - The card over Wi-Fi, for a faster backup (owner, 2026-12-18, who proposed it and then
    ruled the cable good enough): the knob lists the networks it sees, the flasher asks for
    the password and gives it to the knob down the cable, the files go over the home
    network and the knob forgets the network. The cable carries 0.6 to 0.8 MB a second and
    this chip's USB 1.2 at most. Nothing of it was built or measured: the card writes at
    about 1 MB a second, so a fill may gain little, and its clock (20 MHz now) was to be
    tried at 40.
  - The card as a USB drive, to browse it by hand from a computer (owner, 2026-12-18: serial
    now, the drive later). ProxyStick's TinyUSB mass storage is the place to start. The S3's
    one USB port is then a drive or the serial port esptool needs, so it is a mode entered on
    purpose and left by a restart, and the knob lets go of the card while it is a drive.
- **A page that stays blank on one phone or tablet, and how to recover it** (owner,
  2026-12-17: "it needs documenting on how to recover"). The owner's iPad, a big screen
  opened from its Home Screen icon, showed a blank blue page from the update at 12:55 on,
  through restarts of the knob and of the icon, while the same address worked from a
  computer. Deleting what the iPad kept for the knob cured it. Which of the two steps did
  it was not noted: deleting the icon and adding it again, which deletes the icon's own
  data, or Settings, Safari, Advanced, Website Data.
  - Document the recovery: in Help, both the firmware's and the card's, and in the
    README. The fault note every page now has (`faults` in `vite.page.js`) says "Close it
    and open it again", which would not have cured this, so it should say this too.
  - Find the cause and fix it. The likely one, not proven: the knob has a browser keep a
    page's own files for a year without asking again (`immutable`, `send_entry()` in
    `os/main/phones.cpp`), and the iPad kept a copy that was cut off when the knob
    restarted during that update. The knob logged no file asked for and not found, and the
    iPad's page never connected. A send that breaks off should not leave a browser with a
    copy it trusts: a length the browser can check, or no year-long keeping.
  - A knob's log doesn't say which pages were asked for, so it could not show whether the
    iPad had asked for anything.
- **A knob with a seat kept from before a restart hides its About and Update pages, and
  nothing says why** (owner, 2026-12-17: "That wasn't obvious"). The table comes back from
  the card at every start, and with anyone at the table the round has no About page, no
  settings code, no reset and no Update page (`engine/navigator/navigator.cpp`, `resting`).
  So a knob switched off with one seat taken can't be updated, nor held on its About page to
  look for an update, until ten minutes have passed with no page open, or the marshal has
  taken the seat away. The owner closed every page and restarted the knob and still
  couldn't reach them. Whether each restart begins the ten minutes again has not been
  checked. Things to weigh: a table brought back from the card with no page open for it
  counting as nobody about; the knob saying on its screen that pages are held back, and
  for how long; and a way to empty the table from the knob.
- **A development channel for releases, promoted to the general release once proven**
  (owner, 2026-12-24: "Now there are knobs in the field I think we need a dev release
  channel where my knobs and anyone prepared for potential usb recovery requirement can
  join in. After it's proven to be fine, we promote to general release."). Why: 2026.12.11
  was published to every Knob after being tried from 2026.12.10 alone, and no gift Knob
  could take it. All of them were on 2026.12.9 and needed the update in two halves
  (`HANDOVER.md`). Not built. The builder's notes on how, for the owner to rule:
  - A Knob already takes its releases from an address it can be told at `/config`, and a
    prerelease on GitHub is never what "latest" gives, which is how the film's store is
    kept from Knobs. So the channel can be one prerelease with a fixed name, whose files
    are replaced each time, and its address is what a Knob on the channel is given.
  - Joining should be a switch at `/config` that says a USB cable and a computer may be
    needed to recover, not an address to type.
  - What is promoted should be the same files, byte for byte, with the release's version
    already in them, so that what was proven is what everyone gets, and a Knob on the
    channel finds nothing new when it is promoted. `tools/release publish` would gain a
    step for the channel and a step that promotes.
  - "Proven" needs saying: which Knobs, for how long, and the update tried from the oldest
    release in the field, below.
- **Before a release is published, its update is tried from the oldest release a Knob may
  still be on** (2026-12-24, the builder's, for the owner to rule). 2026.12.11 was tried
  only from 2026.12.10 and no Knob on 2026.12.9 could take it. It needs a Knob that can be
  put back to an old release, or the release's own steps run against one. Also not known:
  why Knob OS 2026.12.9 has 4 KB too little for a pack's download in this update, when the
  same Knob OS fetched 2026.12.10's one pack.
- **Updates from a release are built, and nothing has been released** (feedback, section 8;
  the rulings are in `CLAUDE.md`, Releases; built 2026-12-15, `os/main/update.h`). Still to do:
  - `tools/release publish` has never been run: it needs the repository on GitHub. The
    release build's address for releases is `gazoodle/pass-the-knob` on GitHub
    (`os/sdkconfig.release`), which is the builder's guess at the repository's name.
  - A release is built on the owner's Mac. A workflow that builds it on GitHub from the tag,
    as Casa Mia's does, is for later (owner, 2026-12-17). It needs ESP-IDF, wasi-sdk and npm
    there, and no `sdkconfig.secrets`, which a release build doesn't read.
  - `docs/licensing-plan.md`, "Still to check": the owner confirming where the pictures and
    questions came from, and the pages tried on a knob with no internet.
  - The README doesn't say how to put Pass the Knob on a knob someone has bought: the
    flasher's one line (`tools/flasher/flash.py` has both), then the Update page for the
    games. Its table of games has no How Much
    of a Knob? or Hot Potato.
  - A release's notes on GitHub are a table of the parts and GitHub's list of commits.
    There is no changelog.
  - A pack has not come from GitHub itself over HTTPS, only from the stand-in and from a
    redirecting server on the bench.
  - A pack doesn't say which engine it needs, so a new pack may reach an old Knob OS when
    an install stops part way.
  - The gesture on the knob's Update page has been drawn (`tools/screens`) and tested on
    this computer, and not made by a hand: both installs on the knob were started from
    `/config`, which a development build allows.
  - The low battery that refuses an install (`low_mv` in `os/main/battery.cpp`) is a guess
    made with no cell to try.
  - The knob's own About page doesn't say whether there is an update. The browser's does.
- **`os/main/board.cpp` is 595 lines** and must be split before its next change.
- **A fetched pack is not checked beyond its shape**: it must be a whole tar with a title and
  a module, and nothing says who made it. Nor does it say which engine it needs, so a pack
  for a newer engine fails to load on an older one.

## Cloning a Knob, and where a Knob came from

Designed with the owner on 2026-12-21. The record is part built, as the last item says, and
the cloner is built and has worked once.

- **What of the cloner is built** (2026-12-22, Knob OS 2026.12.7-b21, `os/main/clone/`):
  both chips and the card. A hold on the About page looks down the cable, the update's page
  then says "Clone the Knob?" (`Update::clone` in `engine/board.h`), and `os/main/clone.h`
  says what the gesture does.
  - Tried by the owner on 2026-12-22 at b18 and b20, onto a Knob as Waveshare shipped it,
    both on their batteries: Knob OS and the card went across twice, in about 4 minutes, of
    which Knob OS was under 50 seconds. The second chip answered through its bridge at
    115200 and was known for what it is, and then failed at the change of speed.
  - b21 was tried by the owner on 2026-12-22, who said it "seemed to work fine". The Knob's
    log from that run was gone by the time it was read, so which of these ran is not
    known: starting from either way up the plug, leaving alone what the other Knob already
    has, the marker on the card (`state/cloned`), the second chip at 230400 with two more
    tries at 115200. The clone has not been played on.
  - **"Turn the plug over at the new Knob" wants artwork** (owner, 2026-12-22: "I didn't
    notice at first, it was so subtle a message". It can wait). It is a line of words on
    the page that shows the clone's progress, and nothing else changes when it appears.
  - The second chip's firmware comes from this Knob's own second chip, at its `/image`
    (the second chip's 2026.12.7-b1). A second chip older than that can't give it, and the
    clone then stops there and says so. The S3 relays that page at `/esp32/image` in every
    build, which in a development build hands out the access point's password with it.
  - A clone uses a good deal of battery: the owner's Knob ran low after three. It refuses
    to start on a low battery and doesn't look again part way.
  - A miss says nothing on the dial: why no Knob was found (on USB power, nothing
    answering) is only in the log and at a development build's `/usb`.
  - The cloning Knob's internal memory fell to 25 KB at its lowest during a clone, from
    82 KB. Find where it goes before this is called safe.
  - Pulling the cable out while a firmware is being written can still restart the cloning
    Knob: Espressif's port asserts its device is there, and `careful()` only narrows that.
  - The clone carries no record that it is one (below), and nothing refuses a second clone
    onto a Knob that is someone's.
  - The saved log is left out of a clone with `state/` and `tmp/`, which was the builder's.
- **A Knob clones itself onto another over USB** (owner). Plug a new Knob in and hold on the
  About page, which already looks for an update. If a Knob is found, whatever firmware it
  has, the screen says "Clone the Knob?" and two taps, a twist left and a twist right start
  it, with the update's ring for progress. The target is never backed up. Why: a £50 Knob
  then makes the owner's gifts, and anyone's Knob can make another.
  - Nothing is noticed by itself (owner): the port is a host only while the hold looks, and
    only with no 5 V on it.
  - Espressif's `esp-serial-flasher` (Apache-2.0) speaks esptool's protocol from one chip to
    another over USB, and the card can be filled over `os/main/cable.h` once Knob OS is on.
    Check both before relying on them.
  - Refuse a target that isn't an ESP32-S3 with 16 MB of flash, and refuse on a low battery.
  - A development build may clone itself for now (owner: refusing would be a nuisance while
    the owner's own Knob is one). The signing tool is where that is caught. Such a clone is
    a development build on both chips, with the second chip's access point and the password
    all those builds share, so it wants release builds written to it before it leaves.
  - Everything on the card goes across (owner), so a gift's welcome and private games need
    no second step, except `state/` and `tmp/`, which hold the cloner's table, its selfies
    and its used questions. That is what a factory reset would leave. The exception was the
    builder's, put to the owner the same day.
- **A signed record of where a Knob came from**: its serial number, when it was made, its
  battery and the like. The private key is kept on the owner's Mac, outside the repository,
  and the public key is in the repository, so a Knob can check its record. The ledger of who
  was given which Knob is private and stays outside the repository too.
  - The builder's proposals, not yet agreed: ECDSA P-256, because mbedTLS is already in the
    firmware and a browser checks it natively; the record as one opaque line (base64 of the
    JSON, a dot, base64 of the signature), because a phone's clipboard changes pasted JSON;
    the chip's MAC inside the signed part, so a copy fails on another Knob; kept in the
    settings and put back by a factory reset; a version field, so a device key burnt into
    the chip's fuses can be added if Knobs are sold. Until then a changed firmware can claim
    anything on its own screen.
  - The first gift, already given, takes its record pasted into a page of the marshal's that
    is shown only while the Knob has none (owner).
  - A clone is not authentic and says so (owner). It carries a record that it was cloned,
    wrapping its parent's signed line. Its welcome says "Cloned from Knob No. 7" and its
    About page that it is not authentic (owner, of the builder's wording).
  - A clone becomes authentic by being plugged into the owner's Mac (owner), where a tool
    reads its MAC over the cable, asks who it is for, signs and writes the record back.
    Nothing on the network signs. The tool should refuse a gift record for a development
    build (builder's).
  - Later (owner: not now): the one-line installer could offer anyone a record of their own.
    It would need a different key and a different kind of record, since the owner can't
    vouch for a Knob he hasn't seen.
- **What of the record is built** (2026-12-21, Knob OS 2026.12.7-b7): the format and what a
  Knob says of it (`engine/provenance.h`), signing (`tools/provenance`), and the Knob keeping
  its record, checking it and taking one at `/provenance` (`os/main/provenance.cpp`). On the
  development Knob a trial record signed with the owner's key was kept and survived a
  restart, and one for another Knob, a changed one and nonsense were refused. On 2026-12-22
  Knob No. 1 was given its record, posted to `/provenance` over the Knob's own Wi-Fi, which a
  release build takes without the settings key because only a record signed for that chip is
  kept. It survived a factory reset and an update written over USB. Left to do:
  - The owner backs up `~/.config/pass-the-knob/provenance.key`. It has signed No. 1, so it
    can no longer be thrown away and made again: without it no Knob can be given a record
    that the released firmware accepts.
  - Nothing shows the record but `/provenance`: the About pages (the dial's has eight rows already, so look at
    `tools/screens` before adding a ninth), the welcome's line for a clone, and the marshal's page
    for pasting one in, which can post to `/provenance`.
    The record now says who a Knob is for, which they could show too (below).
- **The numbers** (owner, 2026-12-22): the ten Knobs bought with Waveshare's batteries are
  1 to 10. The owner's hand-built ones are DEV, the first, and P1 to P3. P1 was given before
  there were records and has none, and P2 and P3 are still with the owner.
  - `tools/provenance` and `engine/provenance.h` take a whole number, so DEV and P1 to P3
    can't be signed until the record can hold such a name.
  - P1 can't be given its record where it is: the released firmware has no page for pasting
    one in. It wants the marshal's page above, or to come back to the owner's Mac.
- **Who a Knob is for is in the signed record** (owner, 2026-12-22: "so we can surface it in
  future if I want to"), as `for`, beside `battery`. `tools/provenance sign --for` writes it,
  and the firmware reads past what it doesn't know, so 2026.12.7 kept such a record. The
  ten's battery is written "Waveshare LiPo as supplied, 800 mAh", where the 800 is the
  owner's assumption and not measured.
- **The flasher loses a record** (found 2026-12-22). `write_chip` in
  `tools/flasher/flasher/chips.py` erases the whole chip, and the record is in the chip's
  settings, so a Knob set up again with the one-line tool has none, and only the owner's Mac
  can sign another. An update from the Update page and a factory reset both keep it. Whether
  being cloned onto loses it was not looked at. The builder's proposal: the cable's `record`
  command below reads as well as writes, and the flasher asks a Knob that already runs Knob
  OS for its record before it erases, and puts it back after.
- **A gift in one command** is `tools/gift` (built 2026-12-22, its header says how), not as
  proposed below: with no `record` command and so no new firmware, it writes the record into
  the chip's settings with esptool, as a settings partition with only the record in it, and
  reads the Knob's log to see that its firmware took it. The flasher has two options for it,
  `KNOB_CARD` and `KNOB_MADE`. Left to do: make the first gift with it from end to end, which
  hasn't been done, and the `record` command, which is still wanted for the flasher to keep
  a record through a reflash (above). What was proposed:
  - How No. 1 was finished by hand, which is what the command has to do: esptool read the
    chip's address; `tools/provenance sign` made the record; Knob OS alone was written at
    0x10000 with `ota_data_initial.bin` at 0xe000, which leaves the settings; the flasher's
    `Cable` put `welcome/art` (from `tools/art`) and `welcome/bare` on the card; and the
    record was posted and read back with the Mac's unused Wi-Fi joined to the Knob's.
  - A `record` command on the cable (`os/main/cable.h`), so the record needs no Wi-Fi.
  - Two options in the flasher, which stays free of anything of the owner's: a folder of
    more files for the card, and a command it runs with the chip's address whose output is
    the record.
  - `tools/gift` sets both and runs the flasher, asks who the Knob is for, and refuses a
    development build. The picture and the ledger stay outside git.
  - The order: check that esptool's address is the one a Knob checks its record against
    (it was for No. 1), build the three, try them on one Knob with a factory reset, release,
    then make the gifts.
- **A given welcome isn't shown at a start when the film can't play** (2026-12-22). From
  2026.12.8 it follows the film until the Knob is twisted or touched (`start()` in
  `engine/navigator/navigator.cpp`). A card whose `console.pack` has no film skips the whole
  opening, the welcome with it, as a blank card's welcome always has.
  - The development Knob holds a trial record, No. 0, and is in no ledger. It wants a real
    one once the owner has chosen its number.

## Knob OS

- **A Knob counts every detent of its ring for its whole life** (owner, 2026-12-27, as a
  car's mileometer does, to judge how soon rings fail). Not built. To settle: a count for
  each of the two switches or one for the ring; how often it is written, since a write to
  the settings at every click would wear the flash (the builder suggests when the screen
  dims and at a restart or switch-off, so a pulled plug loses a few minutes' clicks); that
  a factory reset keeps it; and where it is read (`/log` and the About pages are the
  builder's suggestion). It says something about failure rates only if it comes back from
  Knobs that are with other people, which is the same question as the item below.
- **A Knob says when one of its ring's switches has failed** (owner, 2026-12-27). A Knob
  has a switch on the ring for each chip and counts whichever works (`engine/ring.h`,
  `os/main/switches.h`), so one can fail with nobody noticing: it is only a warning in the
  log and a line at `/log`. When the second fails too the ring is dead, and that is a
  product return. So a Knob on its spare switch is to tell its maker, or its owner, while
  it still twists. Not decided: where it is said (the About pages, the knob's own screen,
  something sent when it looks for an update), and what the owner is asked to do. Nothing
  leaves a Knob today but its look for a release, so sending it needs the owner's ruling.
  - `/log` can't say that a switch has failed on a Knob nobody twists four clicks, nor
    tell a failed spare from a second chip that isn't answering: it only gives each
    switch's count for the run.

- **The ring counted by interrupt: what is left** (owner, 2026-12-27: "Why are we not using
  interrupts?"). Built that day (`Contact` in `engine/ring.h`, `os/main/knob.cpp` on both
  chips): an interrupt on every edge, and a detent for each closed pulse of 0.4 ms or more.
  Sampling every 3 ms counted 10 of one hard spin's 58 or more detents, and the two chips
  differed (106 against 88) only by which pulses happened to make two samples. Run against
  that spin's recorded edges on the computer, the new rule counts all 58 and none the wrong
  way. On the development Knob since Knob OS 2026.12.12-b4, where the owner twisted it the
  same day: the two chips counted 740 and 739 clockwise and 520 and 523 anticlockwise, and
  the Knob stayed on its own switch.
  - **Where a twist is taken by its direction alone, a spin's detents are lost**: several
    arrive in one event while a page is drawn (about 50 ms). The games' list did this, so a
    medium spin went further than a hard one (owner), and moves by every detent since engine
    2026.12.12-b3, which the owner felt on the development Knob and liked, with Trivia's
    list of categories (622 and 619 detents on the two chips in that run). The knob's round is still one page a
    twist, on purpose (`a_twist_moves_one_page_however_fast` in `engine/navigator_test.cpp`),
    so that a spin doesn't pass a joining code: the owner's to overrule. The menu already
    counted them. Each game's own lists have not been gone through, but for Trivia's categories.
  - The owner feels it with every detent counted, and then decides on a cap. **A cap is a
    setting, never built in** (`CLAUDE.md`).
  - A spin's second detent is still dropped, by the rule for the second pulse a slow click
    sometimes gives as the ring settles (within 250 ms). That second pulse has not been
    traced. A trace of slow clicks shows whether the rule is needed at all.
  - A Knob with two good switches must still never change over. Compare the two chips'
    counts at `/log` after spins.
  - The interrupt handler is not kept in internal memory (IRAM), so a detent during a write
    to the flash is late or lost. Not measured.
  - `knob::trace()`, in development builds at the end of `/log` and `/esp32/log`, goes once
    the above is settled.
  - Games that need a fast input, which the owner listed: a fairground hammer and bell, a
    punch ball, a spinning top, a flywheel. The ring gives 60 detents a second and more.
  - The edge of the glass still stops twisting at the ring's first detent, so a Knob both
    of whose switches are dead one way has no twist that way.

- **Take the time from a time server when the knob is on a home network** (owner,
  2026-12-22). The knob has the time only once a phone opens its page, so a knob left alone
  on a home network has none, and its log is stamped with the time since it was switched on.
  ESP-IDF has SNTP. The time from a phone stays for a knob on its own Wi-Fi.

- **The Eye and other things that live in the dial**. Explore a character that reacts to the
  table, interactive screensavers and little toys. See [the ideas and first experiment](docs/the-eye.md).
- **The finger-lifting time is close to the frame time**: 80 ms of silence is taken for a finger
  lifting (`os/main/board.cpp`) and a frame takes 23 to 47 ms to send. A slower frame could
  split one touch into two.
- **The log was not saved across a factory reset or a change of Wi-Fi** on 2026-12-12, though it
  was across an update. Both go through `restart_soon()` in `os/main/config.cpp`, on a task of
  its own with a smaller stack than the update's. Reproduce it over USB with the serial log
  before changing anything.
- **The log is saved to the card only when the knob restarts itself** (an update, a change of
  Wi-Fi, a reset). After a crash or a watchdog restart only the reason is known. Write the log
  to the card as it goes if that isn't enough. Knob OS 0.20.0 restarted once with a panic on
  its first start after an update, and the knob keeps no core dump (the owner chose on
  2026-12-14 not to add one then).
- **The knob's own page is built into the firmware** (`own_page()` in `os/main/phones.cpp`),
  for a card with no `console.pack`. It only says that the card has no pages, and is still
  plain: it should look like the settings and About pages.
- **A phone's page shows its last state while it is disconnected**, as the prototype's did. It
  reconnects by itself, but nothing on the page says the state is old.
- **A pack that arrives while a page is being sent waits for the page** on the engine's task
  (`os/main/phones.cpp`).
- **Packs can be fetched but not removed** from the settings page.
- **A fetched pack is written beside the one it replaces**, so a card needs room for two. The
  Cave's is 55 MB of a 498 MB card.
- **A game can be added from a file** (owner, 2026-12-13). Someone is emailed a `.pack`, saves
  it on their phone, and adds it to their knob from the settings page with a file picker,
  which uploads it. It needs the settings key, as fetching a pack does, and goes through the
  same check.
- **No settings skin exists.** The firmware serves one from `web/config/` in the console's pack
  if it is there, and nothing has been written for it or tried on the knob.
- **The card is read at 1.65 MB a second** (measured 2026-12-13: 97 MB in 59 s, in 16 KB
  pieces, through `/card`), slow for a card on four wires. Not looked into: the bus's clock,
  which is at ESP-IDF's default, and the size of the pieces read.
- **The knob went silent for four minutes after a download was cut off** (2026-12-13, 0.11.8),
  to pings as well, and the cause was lost when its USB console was opened. If it happens
  again, read `/log` by address once it is back, before anything restarts it.
- **A lookup of `pass-the-knob.local` takes five seconds on a Mac unless it asks for IPv4
  only**, because the knob gives no answer about IPv6. Not looked into: whether a phone's
  browser waits too, and whether the knob can say it has none. `tools/push` and `tools/look`
  should look it up with IPv4.
- **`tools/push` says the knob has taken a file once it has been served**, even when the
  knob's fetch then failed. Have it read the knob's log for "is in place", the new version, or
  "Not updated".
- **The settings code takes 111 ms to appear** (measured 2026-12-13), against under 100 ms for
  the page's code. The firmware logs any event over 100 ms with its time reading the card and
  sending the frame (`os/main/board.cpp`); read that before changing anything.
- **Turning the dial feels disconnected from its clicks** (owner, 2026-12-13, on 0.11.4):
  better than it was, but the pages don't seem tied to the detents, and the owner is not sure
  why. Measured on 0.11.4: of 320 pages shown, three took over 100 ms, and a frame sends in
  23 ms. Not looked at: how long a page takes under 100 ms, whether a fast spin shows one page
  for each detent or drops some, when the haptic tick plays against the page appearing, and
  whether the page should move with the dial. Measure before changing anything.
- **The first visit to a page with a picture takes half a second** (measured 2026-12-13). The
  navigator keeps each picture once made, so only the first visit pays. If that still drags,
  draw the words first. Not yet timed: a picture read from a pack.
- **The second chip serving phones** (owner, 2026-12-14, not built). The link between the chips
  is up at 4 megabaud (`os/main/link.h`, and `docs/design-notes.md` for what was measured), and
  carries only the second chip's log and its firmware. The idea is that it takes connections
  off the S3: big screens, pictures and pages, at an address of its own that the S3's pages
  point at.
  - On the knob's own Wi-Fi the second chip can join it at a fixed address, 192.168.4.2.
  - On a home network the S3 has no access point, so the second chip would join the home
    network itself: the S3 gives it the name and password over the link, and it reports back
    whatever address it was given. The owner has not decided whether it may hold that password.
  - It has no card and about 200 KB of memory, so what it serves comes over the link from the
    S3, or is kept in its 4 MB of flash.
  - Before the link carries much: the S3's UART interrupt is not one that runs while its flash
    is written (`CONFIG_UART_ISR_IN_IRAM`, as `os/esp32/sdkconfig.defaults` has), and the S3
    has not been sent much while it writes its flash or card. A released knob replaces the
    second chip's firmware only in a development build; it wants the settings key.
  - `/link` on the S3 and `/baud`, `/counts`, `/sink` and `/source` on the second chip are the
    speed test. Take them out once the speed is settled.
- **A full table on the web server** (measured 2026-12-14 with twelve scripted phones on the
  home network). The limits are now 40 sockets, 48 TCP connections and a queue of 48 messages
  for the phones (`os/sdkconfig.defaults`). Still to try: twelve real phones on the knob's own
  Wi-Fi, all loading a game's page at the moment it starts.
- **Sound through a Bluetooth speaker** (owner, 2026-12-13): the second chip is the only one
  with classic Bluetooth. A big screen can already make a game's sounds from its page, so
  this is for a table with no big screen.
- **The knob drives the house's sound or video, through Home Assistant or Casa Mia** (owner,
  2026-12-15, an idea only): a game could then have music, clips or pictures in it, played on
  the room's speakers or television. The decision of 2026-12-12 has the knob outside Home
  Assistant's ecosystem and says it could offer a REST API later, and a knob plays without
  ever joining a home network, so a game must still work with none of this there. Games for
  Home Assistant itself came up in the same breath, and the owner stopped the thought.

## The engine and the table

- **Go through every game for what still needs the knob to move it on** (owner,
  2026-12-29: in a game played on phones the knob is only for a spin, dice and cards,
  `docs/style/knob.md`). Starts With…'s marking is done, and has not been played by
  people. Next: Yule's quizmaster (below), Pub Quiz and Trivia. Where a go-ahead waits for
  everyone, the engine still needs the marshal or the knob to give it once everyone is
  ready. Giving it by itself then would do this for every game at once, and would let
  Starts With…'s own "Looks fine" become the kit's "I'm ready". Not ruled.
- **A practice round shows things a real game never does** (owner, 2026-12-27: people
  laughed when the practice's topics came up again in the real game). Each game is to have
  practice questions, words or topics of its own, kept out of what a real game deals.
  Today a practice only leaves what it showed un-used-up, so the same things come next.
- **The practice round on the knob says what is about to happen before anyone knows what
  is going on** (owner, 2026-12-27, who thinks the phones and the big screen say it
  clearly and the knob is where it is hard). Not designed. To look at again: what the dial
  says at each step and when, against what the phones show at the same moment.
- **A smaller film for the Get Ready** (owner, 2026-12-20, who put it off: "a detraction
  from what I want to concentrate on"). `web/ready.bin` is 7.07 MB for 5 seconds because
  every frame is kept whole (`engine/film.h`), and every update of the console's pages
  fetches it. On the owner's knob it showed 54 of the 72 frames of Trivia's 3 seconds, 18 a
  second, and he called it perfect. Measured on the same film on 2026-12-20: only the
  pixels that changed, 4.31 MB, as 27% of them change each frame; the change from the last
  frame deflated, 3.00 MB; Motion JPEG, 1.42 to 3.11 MB by quality; H.264, 0.28 MB.
  Espressif list their software H.264 decoder at 320 by 192 at 23 to 27 frames a second on
  an S3, which is about 12 at this size, so Motion JPEG with their `esp_new_jpeg` is the
  one to try first: time the decode on a knob and look at the thin lines. Nothing was
  decoded on a knob. The same film on phones and big screens was talked of too and needs
  the source video, at 720 pixels or more for a television.
- **The loose LCD and the micro-bot** (owner, 2026-12-17). Outside gameplay,
  an extraordinarily fast spin loosens the screen. It twists and tilts just
  enough to show a sliver of the real PCB, then swings fully away. The red
  SMD flashes throughout the repair. A tiny mechanic climbs out of a hole
  and fetches a spanner twice its size. It leans into each turn of a nut just
  beyond the rim. Show the effort through its stance, the spanner's travel
  and the reset between strokes. It puts the spanner back, disappears down
  the hole and the LCD rotates home. Try fetching the tool from offscreen
  or lifting a surface-mounted chip to reveal a fitted tool chest underneath.
  Calibrate the spin on hardware so ordinary browsing never sets it off.
- **Inside Knob OS** (owner, 2026-12-17). Try the “Knob OS” label on About
  as a secret entrance. The LCD slides aside. The same mechanic emerges and
  opens the main CPU like a lid. The closer the camera gets, the older the
  machinery becomes. Zoom into silicon until its transistors resolve into
  discrete components on a circuit board. Inside one transistor a 1950s
  valve glows with unreleased heat and intent. Go deeper to a steam engine
  (source of the Steam Room leak), then a vast Babbage Difference Engine
  with ranks of turning cogs and spinners. Stay there for five seconds.
  Retrace the journey much faster, return to PCB scale and swing the LCD
  back into place. Keep both effects off the gameplay path.

- **Improve the game engine and kit graphics on the dial** (owner, 2026-12-17).
  Start with the visibly stair-stepped circles on Trivia's King Midas question.
  Add anti-aliased edges to shared drawing primitives so games benefit together.
  Compare the same scene before and after on the 360 × 360 panel. Precompute
  reusable coverage where possible and measure frame time and memory on the
  Knob before extending the approach to other shapes.

- **The knob's About page shows its power as it was when the page was drawn** (owner,
  2026-12-17, who saw it and said it is fine for now): the picture and the words don't
  change when the plug goes in or comes out, or when a bar is lost, until the page is left
  and come back to. Nothing tells the engine that a board's power has changed.
- **Carrying on after the power is lost** (owner, 2026-12-14; feedback, section 1b). Half of it
  is built (2026-12-15): the table is kept on the card and comes back, and every page finds the
  knob again and loads itself afresh (`CLAUDE.md`). What is left: at power-up, if a game was
  running, the knob offers to carry on from the game's last save, by a twist and a tap, and
  every phone is told the state at that point. Each game has to keep enough to do that, and be
  tried with the power pulled. The medals, the marshal and controllers given to seats are lost
  at a restart too. The knob clears `tmp/faces/` when it starts; once it can carry on, it
  keeps them until carrying on is declined (`engine/engine.h`, the constructor).
- **A game is not told who holds the knob except by asking for it to be passed.** The horse
  race's rider is still the one name the marshal gives (`knob <name>`), not a seat, so whoever
  holds the knob is one name for the whole evening on the leaderboards.
- **A game can't ask whether a big screen is there.** Colossal Cave will want to, to choose
  where its picture goes. Add the call and the event to the games' contract with that game.
- **The games say little in the knob's log** (2026-12-14). Yule logs nothing. Each game should
  log what it does and why: a deal, a round starting, whose turn, a go-ahead, the end.
- **Text wrapped for the round screen is still each game's own** (2026-12-13). `games/sdk/words.h`
  has had a shared `wrapped()` since 2026-12-17, which How Much of a Knob? uses. Trivia and
  Pub Quiz each still have a copy of the same function, to be taken out for it. Yule wraps by
  counting characters, as the prototype did, and Colossal Cave by measuring its own text in
  pixels. Sharing one in `games/sdk/knob.h` would change where Yule's lines break, so it needs
  the owner's eye on Yule's screens. Colossal Cave doesn't use `knob.h`'s shared helpers yet
  either: its `touched()` and its seats are the places.
- **The guide for phones and the big screen, what is left** (2026-12-24). The kit has the
  shell: `docs/style/phone.md` and `docs/style/big-screen.md`, each under "Built", say
  what, and under it what is not. What is left is in each game's page and not in the
  kit: the five kinds of job each with one layout, a choice as chips on a phone, what
  each page still shows that belongs behind More (Yule's lobby has the selfie), Yule's
  own line for someone watching, a break in More, which wants a ruling on whether every
  game is to have one, and on the big screen the three bands and the one order for a
  reveal. The marshal's page keeps two links that leave a game's page.
- **The hold's menu, what is left** (2026-12-24, `engine/engine/menu.cpp`; the rulings are in
  `docs/style/knob.md`, "Hold" and "Getting about"). Built: the menu, System and Restart.
  Not built, each of them ruled:
  - The Easter egg, a hold at the centre and then a twist. The ring and the twist that
    cancels a hold were built on 2026-12-24 (`pressed()` in `engine/engine.h`), and nobody
    has yet seen the ring on a Knob: only a finger on the glass draws it.
  - The marshal's switch that stops the knob's hold from opening the menu in a game. The
    pause and the marshal's "Carry on" were built on 2026-12-24 (`Engine::pause()`,
    `web/kit/Paused.jsx`), and no table of people has tried them.
  - The joining codes, put over a game from the menu, don't pause it.
  - A game's own lines in the menu. Until then a break in Trivia is asked for on a phone
    alone (its hold went on 2026-12-24), and Starts With…, How Much of a Knob? and Colossal
    Cave keep a hold of their own in play.
  - The hold that does nothing in a horse race, a round of Ravenous Raptors and Hot
    Potato's hand-over is still there. The long hold of 2 seconds is how the menu is
    reached in those, and it was to go. A controller's B is a hold, so it can't make one.
    The builder left it on 2026-12-24, though the menu now pauses the game: a thumb resting
    on the glass in a race would stop it for the whole table, Hot Potato has no marshal to
    switch the hold off, and nobody has played either that way. It is the owner's to say.
  - The round rebuilt: the settings code, the reset, the update and About in System alone,
    and pages that don't come and go with who is about. System opens them whoever is
    about, and they are still in the round of a knob with nobody at it.
  - "Back" on a page of the round goes to the game last looked at, which is what a hold
    did there. The builder kept it, and the owner has not said what Back does there.
  - In a game, System has only Restart, because its other pages are the navigator's.
  - Help is one page of the four moves. How the game being played is played is to go there.
  - A hold at the middle of the knob's own pages opens the menu when the finger lets go,
    because the Easter egg starts there.
- **Choices on the knob, what is left** (2026-12-24, `engine/wheel.h`, which a game
  reaches through `games/sdk/choice.h`). All ruled in `docs/style/knob.md`, "Choices":
  - The wheel as a real cylinder that rolls. The screen showed about 17 frames a second for
    the first screen's film, so a roll of 200 ms is three or four frames.
  - What a game still lays out for itself with the engine's chip, and is to be the
    engine's whole: the four answers all on the screen and the pair (`choice.h`), which the
    engine has its own of for its questions (`Wheel::all()`), and the green band. The "go
    on" chip works out for itself how wide it may be low on the round screen (`way_on()`
    in `knob.h`), which the engine is to say.
  - **A pack now needs the firmware it was made for.** Every game calls `chip`, and four
    call `wheel`, which a firmware before 2026.12.11 hasn't. A pack loads there and fails
    when it first draws a chip. An update fetches the packs first and Knob OS last
    (`os/main/update.cpp`), so a Knob whose update stops between the two has games that
    fail until it is updated again. A pack should say which engine it needs, and the
    update should not leave the two apart.
  - The highlight following a finger as it goes down, a drag as a twist, the controller's
    coloured badge for A, B, X and Y, and the "no" that the owner is to choose by feel (it
    is a buzz).
  - Yule and Starts With… are not on it, and Yule, Colossal Cave and Starts With… still say
    "Tap to…" for a way on. Yule's lines carry "Twist: back" too, with no room for that
    and a chip, so they go when its choices are a wheel. The horse race, Ravenous Raptors
    and Hot Potato say "Tap to…" of a move in play, which is the game's own.
  - Trivia, and probably other games, move a list one place for a twist of several clicks.
    The knob's own pages do too, seen on 2026-12-24 when a script twisted three at once.
- **What the scores left open** (2026-12-13, `engine/scores.h`).
  - The horse race's cup and Raptors' round end on the engine's leaderboard on the dial, in
    place of the screens they had. The owner has not yet judged either on the knob.
  - The dial's leaderboards show the rows that fit, six for a game and seven for the evening.
    A phone's page shows them all.
  - Colossal Cave and tic-tac-toe report no scores.
- **What the marshal left open** (2026-12-14, `engine/table.h`, `engine/role.h`).
  - A seat is taken away only between games. A game holds seats by their numbers, and taking
    one away moves the rest down, so a game from the card refuses (`Game::unseated()`). Mending
    a game that someone has dropped out of is still each game's own business.
  - Nothing in the engine can stop a game showing the marshal an answer: the engine doesn't
    know what a game's messages mean. What holds today is that the marshal's own commands are
    all in the table and reach neither the scores nor what a game tells a seat, and that
    `games/sdk/knob.h` tells a game's author not to. `tools/monkey`'s secrecy checks could be
    made to watch the marshal's phone.
  - **In a game started with no phones, a phone that joins part way and asks to be the
    marshal is asked about on the knob at once**, over play, and the holder's next tap makes
    them the marshal in place of being their move (found 2026-12-21, in every release).
    `Engine::asked()` waits for the next go-ahead only once the game has asked for one
    (`gated_`), and a game started without phones skips its first. Mended in Trivia alone,
    with a test. Seen on this computer in every other game then built but Ravenous Raptors,
    once a round was on. Trivia's mend may suit the horse race, Round the Houses and Pub
    Quiz. Starts With…'s spoken round asks for no go-ahead, so there the phone would wait
    for ever. It costs an interrupted turn, and nothing is lost.
  - Handing the role to someone with no phone, or whose page is closed, does nothing, and the
    marshal's page only says they need their page open.
  - Asking to be the marshal takes the knob's screen until it is answered, in a game as well.
    A seat that was refused waits 20 seconds before it may ask again (`ask_rest_ms`). If that
    is used to spoil a game, refuse asking while a marshal's page is open.
  - The lapse after a minute and the minute's grace (`engine/role.h`) have only run in the
    host tests.
  - The marshal's own link to `/config`, with a key of its own (`CLAUDE.md`), is not built.
- **What the marshal's page left open** (built 2026-12-22, `web/kit/Marshal.jsx`; the owner
  put the first two off on 2026-12-21).
  - **The marshal can overrule what a player says of themselves**, their age first: the
    mischievous will say they are 3 so that a game goes easy on them. Once the marshal has
    set it, the player can no longer change it. Today the marshal sets anyone's age on their
    line (`engine/table.h`), and the player can set it straight back.
  - **The big screen says so**, for everyone to laugh at: what the player tried, and that
    the marshal caught them. Not settled: what else is overruled this way, and the words.
  - The knob's holder is still an entrant of its own in the engine and the games
    (`knob::holder`), which is how the dial's answers score in Trivia and the knob's horse
    in the horse race. Only its card went: the marshal names it on the Knob tab. Making the
    dial's score someone's at the table is a change to every game that uses it.
  - The page doesn't say which games suit the table as it stands: six people sharing one
    knob suits the games that are passed round, and Trivia and the horse race want a phone
    or a controller each.
  - The records can't be deleted or exported, and a factory reset clears them (owner,
    2026-12-21: read-only for now). They are told ten at a time (`engine/records.h`).
  - The firmware's plain pages have no marshal's page: it is the kit's, from the card.
- **What the go-ahead left open** (2026-12-14, engine 0.8.0).
  - Decisions the builder made that are the owner's: Yule is left to its quizmaster, with
    only the marshal's step back; what counts as moving on is the start, the next race,
    round or turn, and playing again; the describer's taps and the choices in Starts With…'s
    menu stay on the knob; tic-tac-toe and Colossal Cave ask for no go-ahead.
  - With no marshal the knob gives the go-ahead and there is no step back, as only the
    marshal's phone has it.
  - A go-ahead waits for everyone only at a game's start, and at each race or round of the
    horse race and Ravenous Raptors. Between turns of Round the Houses and rounds of Starts
    With… the marshal just gives it.
  - Yule's step back has no test and its page was not photographed. Ravenous Raptors has no
    test of its module, so its go-ahead and step back are checked only by the monkey and by
    hand in `tools/sim`.
- **A break in the other timed games** (`knob::paused()`, the kit's `Pause`). Only Trivia
  offers one. Starts With… between rounds and the horse race between races are the places.
- **Made-up players** (owner, 2026-12-14, not built; the decision is in `CLAUDE.md`). Not
  before Christmas 2026.
  - The engine's part: a seat marked as made up (`engine/table.h`), which wins no medal as a
    game's made-up entrants already don't (`engine/scores.h`), is skipped by `knob::pass()`,
    and is never the marshal. A game says in its pack that it can play them, beside
    `players`. Where the knob objects that the table is too small for such a game, it offers
    to make up the number.
  - The games' part, each its own. The horse race's spare horses and tic-tac-toe's opponent
    are there already and would move onto the engine's seats. Ravenous Raptors is the easy
    next one. Starts With… needs answers written for its 216 questions and 20 letters. In
    Yule a made-up player could vote and could not tell a story. Round the Houses can't have
    one.
  - The knob should say which games can be played alone, in "What next" or on each game's
    page. The owner approves the words.
  - Scripted phones against a real knob, for the owner to feel a full table's game there.
    Not checked for `tools/monkey`'s players: whether they can be pointed at a knob's `/ws`.
    `tools/playtest`'s can't: the driver sets the engine's clock through `tools/sim.mjs`.
- **Voting a player out of a game's play** (owner, 2026-12-15, deferred). The owner's idea
  for a player who holds a game up: the table votes them out. Not built, because since
  2026-12-15 only the marshal could hang a game and the table can overrule them
  (`engine/role.h`), and because each game would have to cope with a seat dropping out part
  way. Build it if a real evening shows one player hanging a game.

## Pages, the kit and the big screen

- **The big screen, from the games of 2026-12-27** (owner):
  - The television went to its screensaver again and again. Codex tried a silent,
    transparent film playing in the page, and that is to be tried again: nothing of it is
    in the kit. The browser's own way, a screen wake lock, is refused on a page served by
    plain http, which the knob's are. Which television, and whether the page was cast,
    over AirPlay or in the television's own browser, was not noted, and each may differ.
  - It needs more work to be the centre of a game. Not designed. The end of a game and
    Starts With…'s rounds now say who won (The games, below), and that is the first of it.
  - A shout from More showed nothing while a game was on, because bubbles were made for
    the lobby. People expected it wherever the box is offered. To design: show a shout on
    the big screen in every game, somewhere that never covers play, or take the box away
    while a game is on.
- **The site's pages for a Knob's owner, after 2026.12.11** (2026-12-24, `site/public/`).
  `update.html` has the update in two halves, because a Knob on 2026.12.9 or earlier can't
  fetch 2026.12.11 from its Update page (`HANDOVER.md`). Once every Knob given is on
  2026.12.11 the first half can go, and the page says only how a Knob with the menu is
  updated. `releases.html` was written by hand from `CHANGELOG.md` for its one release.
  With a second release it should be made from the changelog, so the two can't differ.
- **A phone stopped talking to the knob and wouldn't come back** (owner, 2026-12-23, his
  own phone, with seven phones at the table, twice). Only restarting the knob cured it.
  Not looked into. What isn't known: what the phone showed, whether it was still on the
  knob's Wi-Fi, and whether the other six went on working. The web server's sockets are a
  known limit (The engine and the table, below), and a signal to phones that could stop
  for good was mended on 2026-12-24 in a build that is in no release.
- **Try a nudge's noise on an iPhone and an Android phone** (2026-12-24). No phone had
  ever made it, because the page unlocked its sound on a finger going down, once, which a
  browser counts for nothing. It now unlocks as each touch ends (`useSound()` in
  `web/kit/Nudge.jsx`, and Yule's own sounds the same way). Measured with a touch in
  Chromium on a computer and on no phone. Still so: an iPhone has no `navigator.vibrate`,
  so it makes the noise and doesn't buzz.
- **Every game's "you can act now" pulses** (owner, 2026-12-17, the second pass after Starts
  With…; `beckon` in `CLAUDE.md`). Go through each game's pages, the dial and the kit for
  what a phone is expected to do or may do, and give it the kit's `beckon`: "I'm ready", the
  Nudge, Trivia's answers, the horse race's gallop, Round the Houses' turns, Pub Quiz's
  answers and clue, Yule's votes. One thing at full strength on a page at a time. This is
  part of feedback section 2, where to look. The knob's dial has no pulse yet: that belongs
  with the dial's kit (step 6 of `docs/look-and-feel.md`).
- **The kit's `Dispute` card is used by nothing** since Starts With… took its challenges to a
  vote (2026-12-17). It stays exported, because the kit's list is a contract with packs that
  arrive separately (`web/kit/index.js`), and can go once no pack on a knob uses it.

- **What the big screen's lobby still lacks** (2026-12-15; the lobby itself is built,
  `CLAUDE.md`):
  - The marshal can't silence someone who shouts what they shouldn't. They can take the seat
    away between games, which is when the lobby is shown. The builder left it out as not
    needed yet.
  - The box to shout from is on the console's page only. A game's page before it starts
    (Yule's lobby) shows the wanderers on its big screen and has no box: it is one line,
    `<Shout />` from the kit.
  - Twelve people cross each other as they walk, and their names cross too. Each walk heads
    for the emptiest place, which keeps them apart when they stand.
  - Not tried: a real television, a real phone's camera for the larger picture, and twelve
    phones sending selfies at once now that each is up to 110 KB.
- **Selfies: what is left** (built 2026-12-14, `CLAUDE.md`).
  - Nobody has taken one with a real phone's camera. Only a headless browser and scripted
    phones have. To judge on a phone and a television: whether 256 pixels is enough, and how
    a photo taken sideways comes out.
  - Faces are not yet in Ravenous Raptors, which is drawn on a canvas, or the go-ahead bar's
    "Not ready" names.
  - On the dial, later: the phone would send a second small copy in the knob's pixel format
    at the same time. The obvious place is the screen that asks for the knob to be passed.
  - A phone can send selfies as fast as it likes, and each is a write to the card. Fine among
    friends at one table.
- **The kit's sound button covers the last row of a big screen's leaderboard** (seen
  2026-12-15 in Trivia's made-up states, at 1920 by 1080 with twelve at the table). It is
  the kit's, so every game's big screen has it: the button wants a place that nothing scrolls
  under, or the page room at its foot.
- **The kit's `Pause` is not on the specimen page** (`web/specimen.jsx`).
- **Trivia's page has two buttons written as `className="choice"`** that should be the kit's
  `Choice` (`games/trivia/web/src/main.jsx`, the game's length and the pick).
- **No game or page has a painting yet.** The games' page and every game show the engine's
  placeholder. A painting goes in as `web/art.png` or `games/<name>/art.png`, 360 by 360.

## The games

- **Sending a pack from a phone** (2026-12-29, `packs::take()` in `os/main/packs.cpp`): built
  and not yet tried on a knob. To try: a game's pack from an iPhone and from Android on the
  knob's own Wi-Fi, a file that is not a pack, and `console.pack`, which is 20 MB and holds
  the knob's web server for as long as it takes to arrive. The marshal's page has no way to
  send one, because the marshal's own way into `/config` is not built. The `dev` prerelease
  on GitHub, made that day to get Shove Off onto a knob in a pub, can go once this works.
- **Shove Off** (2026-12-29, `games/shoveoff/DECISIONS.md`): on the development Knob since
  2026-12-29, when a child of seven played it. Still to do: its row in the README and `docs/covers/shoveoff.png`; a big screen that
  opens after it has started keeps the briefing over the board, because the kit puts that
  away only on a go-ahead or a running time; 6 by 6 boards, a 4 by 1 piece, creatures that
  only go the way they face, and a hint, which the owner and the builder talked of; a way
  to start a level again or go back to an earlier one part way through; the levels'
  numbers of moves tuned now that a child of seven has played; and `make-levels.cpp` takes 50 seconds.
- **Trivia: the fastest right answer scores more** (owner, 2026-12-27, asked for by people
  who played, "to encourage hysterical clicking"; not built). It goes back on the ruling
  of 2026-12-15 that speed earns nothing, so the questions below are the owner's.
  - Ruled: it is for phones only, and it is not offered in a game where someone also
    plays on the knob, so that nobody gains from which they answer on. Playing on the
    knob is optional.
  - Proposed by the builder and not answered: a mode the marshal turns on at the start
    and off unless chosen, so a table with children or slow readers plays as now; the
    bonus goes to the first right answer only, and not by a scale of seconds, which Wi-Fi
    would make unfair; a controller counts as a phone; no penalty for a wrong answer until
    it has been played, though pressing anything at once then wins the bonus one time in
    four.
- **The heading over a list of categories is still drawn on the list's top edge** in Trivia
  and Pub Quiz where it has two lines ("picks a category", "chooses a category", "Six
  questions"), and Trivia's "or on their phone" is on the bottom edge (2026-12-27). The
  list is painted first now, so nothing is wiped out. `tools/screens` twists a list only
  once, so no picture shows the top edge.
- **A category's highlight on phones and the big screen is Trivia's alone** (2026-12-27).
  Pub Quiz picks a category the same way and doesn't say where the knob is.
- **Yule moves on by the table's go-ahead, as every game does** (owner, 2026-12-24: Yule
  is a game like every other). It is moved on by its quizmaster on the dial now, which was
  the builder's choice under the rule, since withdrawn, that Yule feel as the prototype
  did. The style and UX guide (`docs/style/`) applies to its dial and its page too.
- **Pub Quiz** (`games/pubquiz/`, built 2026-12-16, `DECISIONS.md` there). Played on a knob
  with three phones on 2026-12-21 and reworked after, so some of this may be overtaken.
  - Try it with two families, two phones and one knob, including a round where a child
    takes over the team's phone (owner, 2026-12-16). The best bit to listen for is "I told
    you it was that one!" The 60 seconds to huddle and the 45 for the clue are guesses.
  - A team's name is the name its phone joined with. A table that joined as people and
    then plays in teams has people's names for its teams, unless the marshal renames each.
    A name asked for in the game would mend that, if it turns out to matter.
  - It has its own decks, so a question asked in Trivia can come up here the same evening.
  - `tools/monkey` reaches every phase but the final scores in twenty runs. The module's
    test plays those.
  - `tools/screens.cpp` is 590 lines with Pub Quiz's two added: the next game's screens
    want it split first.

- **Pass the Wind** (working title, 2026-12-16). Could Nudge be a game in its own right?
  While we were trying the new farts on real phones, one player thought we were already
  playing it. Start with what made that fun. Pick a mate, make their phone fart and try
  to keep a straight face.
  - Try a round of "Who dealt it?" Keep the sender secret until the table has had a
    chance to point fingers. See whether that adds to the fun of simply nudging each other.
  - Reuse the 16 sounds in `web/kit/farts.js`. Allow time for the 9-second Standing
    Ovation to finish. Especially the bit after everyone thinks it's finished.

- **How Much of a Knob?** (2026-12-17, `games/howmuch/DECISIONS.md`). It was built without
  the round on a beer mat that this list asked for first, because the owner wanted it for
  that night. Still to do: the owner reads its 179 behaviours; the children's scale; a ruder
  list as a second file; and whether three places out of eleven scoring is too few.
  The same notes (`docs/game-ideas.md`) have a family drawing game and a secret ballot, with
  credit to Hotspot Arcade and CYD-Trivia.

- **Hot Potato** (2026-12-17, `games/hotpotato/DECISIONS.md`). Built in a morning for that
  night and not yet played by people. Still to do: tune the numbers at the top of `game.h`
  once it has been played (the count's beats, the fuse, the two seconds of "Hands off!",
  how near a spot a tap must land); tasks that get harder as a game goes on; and carrying a
  game on after the power is lost, which this game and How Much of a Knob? would be the
  first to use (the item on carrying on, above).
- **The spin for who goes first** (2026-12-17, `games/sdk/spinner.h`) is code two games
  include. It belongs in the dial's kit when that is built (`docs/look-and-feel.md`), and
  Round the Houses and Starts With… could then begin with it too.

- **The horse race** (`games/horserace/`; feedback, section 7, for the faces and the oval).
  - Power-ups and hazards (owner, 2026-12-13): a power-up makes each left-and-right pair a
    double or a treble stride, and a dog may run across the track. None in the first race of
    a cup.
  - A phone gets no sign of a mistake (owner, 2026-12-13): a press on the wrong side, or one
    that came too soon, counts for nothing and the page says nothing. It wants a sound or a
    buzz, an "oops".
  - The big screen did not change at the end of a race (owner, 2026-12-13, on the knob). Not
    reproduced: in `tools/sim` it shows the result, and the knob's log for that session has
    no message that failed to queue or send.
  - The horses move a little jerkily (owner, 2026-12-13). The knob tells the pages where they
    are five times a second and the page glides each for 200 ms. Not measured. Two things to
    try, measuring before and after: whether the knob's small messages are held back waiting
    for the last to be acknowledged (`TCP_NODELAY` is not set in `os/main`), and a glide a
    little longer than the gap between messages.
  - The handicap (2026-12-13, from the knob's log): a race took 20 to 23 seconds, and the
    knob's rider rode about 4.2 swings a second. In the last three cups that evening the
    knob's rider won seven races of eight. `knob_stride` in `game.h` is the number.
  - The page has not been looked at when a spare horse gives way to someone who sits down
    between races. The rules' test covers it.
- **Round the Houses** (`games/describe/`; feedback, section 6).
  - Its numbers (`game.h`) await a real table: 60 seconds, the easier words under 12, the
    0.7 seconds after a new word in which a tap counts for nothing, and the 10 seconds
    before the dial points out the skip. If describers fish for easy words with skips that
    cost nothing, a pause of a second or two on each is the fix.
  - The big screen's stage is a first cut, looked at with made-up tables only. A bubble on
    the watchers' top row can lie over the words guessed, and "Tap for the clock's tick"
    over a watcher.
  - Who plays is settled before a game and not during it. Someone who sits down late plays
    from the next game.
  - A quizmaster's average is rounded to a whole point, because the engine's scores are whole
    numbers (`engine/scores.h`). An exact average needs the engine, the firmware and
    `web/table.js` to carry fractions. The owner has not said whether the rounding will do.
  - Each for themselves, at a real table: whether a round is too long a wait at seven or
    more, where each person guesses for one minute in six, and whether the dial should say
    who is quizmaster.
  - It deals its words with its own code. It should move onto `games/sdk/deck.h`, which was
    written from it, reading the files it has already kept on knobs. Until it does, the
    game after a practice round begins with the words the practice showed.
  - A wrong tap by the describer can't be put right (owner, 2026-12-27, whose note was
    cut short and who can't now say which tap: got it, skip, or the end of a turn). To be
    watched for at the next game.
  - The table of 2026-12-27 thought it played well.
- **Starts With…** (`games/startswith/`; feedback, section 5).
  - The numbers to tune are at the top of `game.h`: 3 minutes to write, and 5 seconds for the
    spin and the count-in. The marking's length with a full table has not been timed.
  - The big screen's tick for the last ten seconds has only run in a headless browser. It
    needs trying on a television: cast from a Chrome tab, over AirPlay, and in a television's
    own browser, which may not make a sound at all.
  - The letter is drawn at 96 pixels. A 128-pixel font would be the twelfth in the engine's
    list (`tools/make_font.py`, `engine/wasm_game.cpp`, `games/sdk/knob.h`).
  - A short game never asks the last six questions of each set. If that matters, order each
    set with the six least wanted last.
  - From the games of 2026-12-27 (owner), all wanting design:
    - The game's own question about two answers a slip apart (built 2026-12-29, `spot()`
      in `game.h`) has not been on a Knob or looked at on a phone (`?mock=spotted`). To
      watch with people: whether a vote opening as a question appears adds to the page
      moving under them, below.
    - Each round now shows who won it, and the end of every game has the kit's fanfare
      (built 2026-12-29, `web/kit/Fanfare.jsx`), seen in made-up states only. Left:
      - The films behind them are not made: `docs/fanfare-films-brief.md` is the brief.
        A film has been tried with a test pattern and no real one.
      - Where people stand in the game is still hidden until the end, by the ruling in
        `DECISIONS.md` ("so nobody gives up part way"). The table of 2026-12-27 also
        wanted to know where they stood. The owner to rule.
      - No other game shows a round's result with `Podium`. Trivia, Pub Quiz, Yule and
        the horse race's cup have rounds.
      - The knob's own final scores are as they were. A film for the dial is in the
        brief, and playing it needs the engine.
      - Not tried: a real television, a real phone, and a fanfare while a marshal's page
        or More is open.
    - Some people felt that reading out your own answers was part of the fun. To discuss.
    - The page moved under people, most of all when someone challenged an answer: it
      jumped and left the others confused. To discuss.
    - "Retract my answer", for someone who put a wrong answer in for a laugh.
    - It wasn't clear whether or how to say that two other people's answers were the
      same. Only one of the two can claim it (`can_claim()` in `game.h`). The game now
      asks where they are a slip apart, and "Tom" and "Thomas" are still for the two.
- **Trivia** (`games/trivia/`, the decisions in its `DECISIONS.md`; feedback, sections 2 and 3).
  - Teams wait on the sides being lifted out of Starts With… into the kit and engine. Until
    then everyone plays for themselves.
  - The owner has not approved the first 820 questions, in eighteen categories
    (`questions/`), nor read the three "Fiendish" categories the builder wrote: what the web
    could not confirm is said in each question's `check`. The 495 the builder wrote have been
    read by nobody else.
  - The 20 seconds, the 6 for the right answer, rounds of 5 and the share of questions for
    children are to be tuned in play (`game.h`, `main.cpp`).
  - Not looked at: the made-up states at 390 wide, and the lobby and picking states after the
    answers went to one a line on phones.
- **Trivia on the knob alone** (owner, 2026-12-16, asked for so that it can be tried with no
  made-up players, discussed and deferred the same day; nothing is decided or built). Today
  it needs one phone joined: the rules refuse to start with nobody seated, and the pick is a
  seat's turn, so with no seats there is nobody to name and the pick can't move on. The
  holder already plays on the dial and the dial already makes the pick. The builder's
  proposal, not agreed: start with nobody seated, with the holder in from the start and
  every pick theirs ("Your pick"), and a phone that joins part way plays from there. Two
  things for the owner: whether the knob still objects to the table's size (the pack says 2
  to 12, and how the engine counts the holder there was not checked), and whether a game of
  one gives a medal (the builder would give none; what the engine does with one entrant was
  not checked).
- **"Go for broke" in Trivia** (owner's idea, 2026-12-15, discussed and deferred the same day
  so the project gets finished; nothing is decided or built). The question is shown first
  with no answers, and each player has about 5 seconds to choose "Go for broke" or "Give me
  the options". Going for broke is a box to type the answer into, for double points. The
  owner also liked points for a question's difficulty (every question has a `level` of 1 to
  3). What the discussion found, all of it the builder's and none of it agreed:
  - No answers may be shown anywhere (big screen, dial, other phones) until every typed
    answer is in, or whoever is typing copies the right one of four.
  - Whoever plays on the knob or a controller can't type, so can't have the double.
  - Not every question works without its answers ("which of these", "Finish the line", true
    or false). Each of the 1,173 would need a flag, drafted and then approved by the owner.
  - Marking: right at once on a match after folding case, accents, punctuation and a leading
    "the", and no fuzzy matching ("1956" for "1966"). A near miss is wrong unless the typist
    claims it, and a claim is the table's decision on the knob, as in Starts With…. Not the
    marshal, who gets nothing that changes a score. "Rowling" for "J.K. Rowling" may want a
    list of accepted answers for a question.
  - Level points on every answer make the children's questions worth least and a Fiendish
    round worth three ordinary ones. The builder proposed them in the gamble only: 1 point
    with the options, 1 plus the level for a typed answer.
  - A marshal's option, off unless chosen.
- **Colossal Cave** (`games/colossal-cave/`, hidden).
  - It is slow to answer on the knob. Measured on 2026-12-13 (Knob OS 0.14.6): a tap that
    only runs a command takes 0.7 s with no card read, so that is the game's own code in the
    interpreter. A tap that brings a new painting takes 1.7 to 3 s, of which 0.7 to 1.6 s is
    reading its 259 KB: the painting lies deep in a 30 MB file and FAT follows the file's
    chain from its start to get there (`CONFIG_FATFS_USE_FASTSEEK` is off). Starting the game
    takes 1.9 s. Not yet measured: Continue on a long adventure, which plays the commands again
    100 ms at a time. Not yet judged by the owner: the swipe, the 14 pixel words and the gold
    box on the glass.
  - Its pack still builds the font trial (`font-samples.cpp`), which chose the fonts and has
    no use now.
  - Its pack on the knob is from before the kit: built on 2026-12-15 and not pushed (55 MB),
    so the knob's cave has its old page with its own copy of the old `table.js`.
  - The factory reset's emptying of `state/` has not been tried on the knob, and nor has a
    save cut off by the power going.
- **A game with no page of its own strands the phones.** The knob then serves its built-in
  page, which doesn't use `table.js`, so the phones don't come back to the console's page when
  the game ends. Tic-tac-toe has a page for that reason. Serve the console's page instead.

- **A bug report from a Knob that is with someone else** (owner, 2026-12-23, not designed).
  A gift Knob showed the red "WASM" message that day and its log could not be had: the
  owner can't reach that Knob's `/log`, and whoever has it doesn't know it is there. So why
  it failed is not known (`HANDOVER.md`). Wanted: a way for a Knob's owner to send what the
  Knob knows about a fault, without a computer and without being told how. To settle with
  the owner before building:
  - What starts it: the Knob offering it when a game fails, a button on the phones' page,
    or Help saying how. A Knob on its own Wi-Fi has no internet, so the phone would have to
    carry the report away, as a file to share or text to copy.
  - Where it goes, and what the owner is told it contains. The log names nobody at the
    table today, which wants checking line by line before it leaves a house.
  - What is in it: `/log` as it is, with the warnings and errors that are kept apart since
    Knob OS 2026.12.10-b2, the versions and the games on the card.
  - A fault's lines are lost when the Knob is switched off, which is what people do when a
    game fails. Keeping the warnings and errors on the card as they happen would cure that.
  - A release has no memory figures in its log (`diag::Heap`), which this fault may need.
- **The development Knob ran out of internal memory after 20 minutes of play** (found
  2026-12-22 on Knob OS 2026.12.9-b12, not explained). After two practice rounds of
  Christmas Cracker it had 31 KB of internal memory free, 7 KB at its lowest, and refused
  every pack with "there was no memory to fetch it with": the 4 KB piece a fetch writes the
  card from couldn't be had. A restart freed it (50 KB free after one). It is not known
  whether the practice round, its help films or something else in that build holds the
  memory. Play a practice round and watch "Internal memory free" at `/log` before a release.
  - The owner wants the cause found (2026-12-23), and it may need diagnostics added to
    Knob OS first, such as who holds the internal memory, logged as it falls.
  - The owner's worry (2026-12-24, after his phone jammed with seven at the table and
    others' were sluggish): that memory was traded for speed when copying was slow, and
    taken from what games need. What the files say, none of it measured against that
    evening:
    - The cable's move to the S3's own USB controller on 2026-12-18 set TinyUSB's buffers
      to 4 KB in, 4 KB out and 2 KB a transfer (`os/sdkconfig.defaults`), and `CLAUDE.md`
      records that the controller's buffers take 12 KB of internal memory even while
      unused. That is the one cost that is paid all the time. Against 50 to 70 KB free at
      rest, of which 32 KB is the reserve, it is not small.
    - Cloning a Knob takes memory only while it clones: the cloning Knob fell from 82 KB
      to 25 KB at its lowest (above).
    - The network's buffers were raised to 64 KB a connection on 2026-12-13, for the speed
      of a file, and `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP` is on, which has the network
      take its memory from the PSRAM first. Whether it does for all of it is not checked.
    - One phone jammed while six went on playing looks more like one connection stuck than
      memory gone, which refuses everyone. The Knob's log from that evening is what would
      say, and it has been restarted since.
    - Measured on 2026-12-24 with scripted phones against the development Knob (Knob OS
      2026.12.10-b2), 7 and then 12 of them for 5 minutes, in the lobby only, with the USB
      buffers as they are and then at 64 bytes each, the smallest the build allows:
      - No phone jammed. None went 12 seconds without hearing the Knob, the Knob closed
        no connection, and the longest gap between heartbeats was 6.1 seconds.
      - The buffers cost 12 KB all the time: 12,032 bytes by the two builds' map files,
        and 82 KB free at rest without them against 70 KB with them.
      - Internal memory, as they are: 71 KB free at rest, 58 KB the least seen with 12
        phones, 27 KB the lowest since the restart, which was as twelve arrived at once.
        Small: 82 KB, 72 KB and 41 KB. The largest free piece was 31,744 bytes
        throughout, and no allocation failed.
      - So in the lobby the buffers take nothing that phones need. With a game loaded,
        which is estimated below at 25 to 30 KB, the 27 KB as twelve arrive could be
        close to nothing. That was not measured.
      - Twelve phones arriving together were slow on both builds, 4.7 and 5.6 seconds for
        the slowest file, so that is not memory. The log has "Event 11 took 704 ms: 649
        reading the card" about once a join.
      - Not measured: play, because nothing can tap the Knob from a computer, and the
        owner's phone jammed during play. Real phones on the Knob's own Wi-Fi. A phone
        that goes quiet without closing its connection. Anything over 5 minutes.
      - The 64-byte build is not one to ship: the cable was not tried with it. TinyUSB's
        usual 512 bytes each would give back 10 KB by arithmetic, and was not built.
    - **Measured in play on 2026-12-24, and the fault reproduced.** A development build
      is now tapped and twisted from a computer (`/dial`, `os/main/files.h`), and seven
      phones in a real browser pressed whatever their pages offered while the Knob was
      worked at random. The driver is a throw-away, `build/memtest/soak.mjs`, and it does
      not play a game well: it only loads the Knob as a table does. The figures are the
      Knob's own log, Knob OS 2026.12.10-b3.
      - A game's module takes internal memory for as long as it is loaded: 36 KB for
        Trivia, 23 KB for Would I Lie to Yule?, 13 KB for the throw-away safe.
      - Something from playing a game is not given back. At rest with eight phones the Knob
        had 60 KB free, the largest piece 31.7 KB. After Yule had been played and abandoned
        and every phone had gone it had 44 KB, the largest piece 9.7 KB. The help films
        are the suspect, not measured: a frame of 16 KB or less is read into internal
        memory and the buffer is kept (`bytes_` in `engine/film.h`), and `help-twist.bin`
        and `help-pass.bin` have frames that small.
      - Then Trivia was started with seven phones: 41 KB free before, 4.6 KB after, 128
        bytes at the lowest. In that second the card could not be read ("allocate_dma_buf:
        not enough mem"), the Knob took Trivia's pack for "not a pack" and served every
        phone the firmware's plain page, which has nothing to play with and stayed for four
        minutes, and the web server refused three connections ("error in accept"). That is
        the owner's jammed phone. Later, with 19 KB free and a game loaded, the Knob
        refused to start an update, and took it once the game was abandoned.
      - The USB buffers are 12 KB of this. Without them Trivia would have left about 17 KB.
      - A comparison build with `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=0`, so that every
        ordinary allocation goes to the PSRAM first (`build/memtest/sdkconfig.psram`): 102 KB
        free at rest, and 95 to 101 KB free through 15 minutes of Yule, Pub Quiz, How Much
        of a Knob?, Christmas Cracker and the horse race with seven phones, the largest
        piece 31,744 bytes throughout, no allocation refused and no phone given the plain
        page. Its slowest event was 762 ms against 325 ms on the usual build, in a longer
        run, so whether it is slower is not settled. The cable, cloning and an update were
        not tried on it.
      - The owner took it as the cure (2026-12-24, `CLAUDE.md`), and it is the setting from
        Knob OS 2026.12.10-b4, on the development Knob and in no release. On b4 an update
        pushed over Wi-Fi was taken. Still to try before a release has it: setting up a
        Knob over the cable, cloning a Knob both ways, an evening with people's own phones
        on the Knob's own Wi-Fi, and whether anything is slower, which a film's frames a
        second and the "Event took" warnings in the log would say.
      - The 12 KB of USB buffers and the help films' frames kept in memory are left as they
        are: with the setting they are no longer what runs the Knob out.
  - Notes from reading the code on 2026-12-23, with no Knob to hand, so none of it measured:
    - No leak was found in loading and leaving a game. `~WasmGame` frees the exec env, the
      instance and the module in that order, `change_game()` drops the old game before the
      next is read, and the board's queue, the phones' outbox (48 at most), the open files
      and the films all give back what they take.
    - Every allocation of 16 KB or less is made in internal memory first
      (`CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=16384`), and only goes to the PSRAM when internal
      memory is full. The 32 KB "reserve" is not kept from them: ESP-IDF gives it to ordinary
      allocations last, but before the PSRAM (`esp_psram_extram_reserve_dma_pool`,
      `heap_caps_malloc_default`). So small allocations can take internal memory to nothing
      while 5 MB of PSRAM is free.
    - WAMR is told to use the C allocator (`runtime()` in `engine/wasm_game.cpp`, whose
      comment says that puts a module in the PSRAM). Only its big pieces go there. A game's
      150 to 250 functions are a small allocation each, with its types, its table and its
      function instances, which by their sizes is some 25 to 30 KB of internal memory for as
      long as a game is loaded. That is an estimate. At rest the log shows 50 to 63 KB free
      of which 32 KB is the reserve, so one loaded game may be enough to explain 31 KB free.
      If a game was still loaded when the packs were refused, there may be no leak at all.
    - Each change of game also loads the page again on every phone at once, and each of
      those connections takes internal memory for a while. That could be the 7 KB.
    - What then restarts the Knob is not known. A small `new` falls back to the PSRAM, so
      it is likelier something that must have internal memory: a task's stack, a DMA buffer
      for the card or the screen, the Wi-Fi. The log saved before the restart says which,
      and is the first thing to read. Whether a card read that can't have its DMA buffer
      is how a game was "malformed" on 2026-12-16 and How Much of a Knob? failed to load
      on 2026-12-22 is worth checking.
    - The PSRAM is the less likely: the navigator keeps up to 12 pictures of 259 KB
      (`pictures_`), 3.1 MB, and keeps them while a game runs, and a game may grow to 4 MB
      (`most_pages`).
    - A development build has diagnostics for it since 2026-12-23 (Knob OS 2026.12.10-b1,
      `diag::Heap` and `failed()` in `os/main/diag.cpp`), on the development Knob and not
      yet through a fault. Every line the engine logs, and every phone's coming and going,
      ends with internal memory free, its largest piece and its lowest. Every allocation
      that fails is logged with its size, its kind, who asked and in which task. A release
      has none of it. Play in and out of games until it falls, then read `/log`.
    - The first log with them, with no game loaded: 70 to 85 KB free, the largest piece
      31,744 bytes, which is the reserve, and a lowest of 40 KB within 8 seconds of the
      start. So the rest of internal memory is in small pieces from the start, and the 40 KB
      is reached before anyone plays. In the run before it, 39,896 was the lowest in an hour
      of phones and games' pages with no game started.
    - Not built: `CONFIG_HEAP_TASK_TRACKING`, which would say which task holds the memory.
      It takes internal memory itself and rebuilds all of ESP-IDF, so it waits until the
      above has failed to settle it. On this computer, a test that loads and leaves a game
      a thousand times under a leak checker would rule WAMR in or out.
    - If the estimate holds, the cure is to keep WAMR out of internal memory: an allocator
      of its own that asks for PSRAM, or a much lower `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL`.
- **Tell WAMR's maintainers that `os_realloc` on ESP-IDF is wrong** (found 2026-12-24;
  `engine/runtime_memory.h` says how, and is what the engine uses in its place). It is in
  WAMR 2.4.0's `core/shared/platform/esp-idf/espidf_malloc.c`: a block that grows and is
  moved to an address that lies the other way against the 8-byte boundary is given back 4
  bytes out of place. It was why a sound module was refused now and then, and why the
  development Knob crashed once while loading one. Reporting it leaves the machine, so it
  is the owner's to say. If a later WAMR mends it, ours can stay: it is tested here.
- **A phone whose page doesn't load at all is left on the browser's own error page** (seen
  2026-12-24, five times in about half an hour with seven phones in one browser on a
  computer). When a game starts or ends every phone goes to another page at once, and now
  and then one phone's request is refused outright. Nothing of ours is on the browser's
  error page to try again, so the phone stays there until its owner loads the page by
  hand. The Knob's log says nothing at that moment. Not tried with real phones, which may
  try again by themselves or may not. A cure to weigh: the page asks the Knob for the new
  page and goes to it only once it has an answer.
  - A likely cause, from reading `os/main/phones.cpp` and not measured: the web server has
    32 connections (`max_open_sockets`), each phone holds one for its WebSocket, and a
    browser opens up to six more to load a page and keeps them open afterwards. Seven
    phones loading at once want 49, sixteen more may wait (`backlog_conn`), and the rest
    are refused. Answering each file with `Connection: close`, as `/log` is, would give a
    connection back as soon as its file is sent. To be measured before it is believed.
- **The practice round, going back and the shared list of questions asked have not been
  on a Knob** (built 2026-12-22; `docs/practice-round-brief.md` ends with what was built).
  Try each game's practice with people, and have the owner read the words the knob says.
  - Going back covers three choices. The rest of the games' choices that are not reveals
    are to be gone through: a length, a pairing, Starts With…'s sides, Yule's and Starts
    With…'s move to the dial's kit (`games/sdk/choice.h`).
  - No page says that a swipe on the knob goes back. Trivia's three seconds may be too
    short to undo a pick in: a step after the pick ("You chose Animals. Tap to begin")
    would lengthen it, and slow every round.
  - Round the Houses' word is shown in a practice only where there is a big screen.
  - The help films of a twist, a tap, a swipe and a pass are played in a practice. Outside
    one they still have no wrong move that calls for them, and the welcome's "Twist the
    knob to begin" is a likely place for the twist.
  - `tools/playtest/run` has not been run on a practice round.
- **The README's "Players" column is still written by hand**, beside each pack's `players`
  file, which says less (found 2026-12-22, when the "How it goes" column was made the
  `description`).

- **Christmas Cracker is built and on the owner's knob** (2026-12-22, `games/cracker/`), with
  Knob OS 2026.12.7-b9, which it needs. It was played through in `tools/sim` and has not
  been played by people. Its `DECISIONS.md` lists the builder's choices for the owner to
  overrule. Left to do:
  - The owner reading the 200 charades through.
  - The films of a pull (2026-12-22): Codex is making them, and none has been on a knob.
    A game can only tick or tap, so the deafening one gets a tap at its bang. The engine's
    buzz would suit it, which a game can't ask for without a new firmware.
  - The briefing never shuts on a page, because it shuts at the first go-ahead and this
    game asks for none. On a big screen what kind of cracker is out is small under it.
    The kit wants a way for a game with no go-ahead to say it has begun.

- **Well, Somebody Did is built and on the owner's knob** (2026-12-21, `games/somebody/`). It was played
  through in `tools/sim` with three phones and a big screen, and has not been on a knob or
  played by people. Its `DECISIONS.md` lists the builder's choices for the owner to
  overrule. Left to do:
  - Someone seated with no phone counts towards the three, but can't answer, so a table
    of three with one of them can't close a question, and only abandoning the game gets
    out. The game isn't told when a page closes, so it can't count phones itself. The fix
    is the engine telling a game when a seat's page opens or closes, or the knob letting
    a question be put aside without a phone.
  - The big screen shows the question and who is still to answer, and is otherwise bare
    while the table answers.

## Tests and tools

- **`tools/test` builds in one folder whoever runs it** (`$TMPDIR/pass-the-knob-tests`,
  `tools/host.sh`), so with several sessions testing, one links against another's objects.
  A pre-commit run failed twice on 2026-12-22 on symbols that were in neither HEAD nor what
  was staged, and 181f4e1 was committed with `--no-verify` for it. A folder for each run
  would mend it, at the cost of building WAMR again each time unless that is kept apart.
- **`tools/push` says little when it fails**: a traceback when the name doesn't resolve,
  and "didn't come" after 30 seconds when the Knob refused the pack because another
  session's was arriving ("An update is under way"). It pushes to `pass-the-knob.local`,
  which two Knobs now answer to.
- **The flasher's download has no timeout and its bar counts files**, so a stalled
  connection waits for ever, and the 86 MB film looks stuck (owner, 2026-12-23, who
  thought it had stopped at 18%). `tools/gift` refuses `KNOB_RELEASE`, so it always
  fetches from GitHub.
- **`esp-serial-flasher` can't change speed through a CH340**: it reads the line coding
  before setting it, which that bridge doesn't answer. The cloner sets it blind
  (`set_speed` in `os/main/clone/loader.h`).
- **`tools/test` takes about 20 seconds** (2026-12-14), over its 15. Each game adds about a
  second, nearly all of it compiling, so it wants the games' tests built in parallel.
- **The next runs of `tools/playtest` with Claude** (owner, 2026-12-14). Run Raptors, the
  horse race, Round the Houses and Trivia, and Yule with `--knowing`. A run with the cap of
  1200 calls costs more than the $2 to $4 of the early runs. The Starts With… prompt that
  tells the players to be as slow and stuck as people has not had a run: the owner stopped
  the first on 2026-12-15. The owner called a halt to running Yule on 2026-12-15, as churn.
- **What the playtests found that nobody has decided** (runs of 2026-12-14 and 2026-12-15;
  the reports are in `build/playtest/`, and they blame the page or the game for faults of the
  harness, so read them with that in mind):
  - Only whoever holds the knob can read it, and the table spends the evening asking what it
    says. Nothing says whether the knob goes to each speaker in Yule or is kept.
  - Yule counts someone whose page has closed in its readies and votes, and names them as
    waited for. A seated player whose phone has gone is still dealt in once dealt.
  - In Yule a tap the moment a speaker is called skipped a story, nobody is named as
    quizmaster, and two bluffers said aloud that they were.
  - The big screen shows nothing of a game played on the knob alone, and play again keeps the
    knob with one person.
  - In Starts With…: nobody could see who was winning or how far through the game they were
    (scores are held back by decision); a silly name had the table asking who it was all
    evening; the countdown's 3, 2, 1 has no words; "Pass the knob to …" was held for 25
    seconds by someone who thought it wanted a tap; "End this round" beside "End the game"
    and "Leave" put two off the menu; the holder rules on a challenge to their own answer;
    nothing says an answer is kept as it is typed; "Snap! I had …" is taken for answers that
    don't match and can't be undone; the marshal's "Show joining codes" took the knob over in
    the middle of marking; nobody knew what "sides" were.
  - The engine's log has a seat's age in it ("Nell is 7"), which `/log` then shows.
  - `/help` doesn't mention the big screen's codes or the swipe.
- **Files over the size limit.** Over 600, to be split now: `engine/table.h` (641; the
  marshal's commands and the go-ahead are the parts to split off). Near it, to be split before
  their next change: `tools/screens.cpp` (599; a file for each game's screens),
  `os/main/board.cpp` (575; its card half), `engine/engine.h` (555; the Console's answers),
  and the games' modules `trivia` (548), `startswith` (546), `describe` (518),
  `colossal-cave` (517) and `yule` (455), each with its dial's drawing to move out. Counted
  2026-12-15.
- **`tools/look` has no cases for the Controllers section of `/config`.**

## The Xbox controllers

What was left open when they were built (2026-12-14, `CLAUDE.md`).

- Only the horse race hears a seat's controller (`pad()` in `games/sdk/knob.h`). Every other
  game is played with one only as the knob. Raptors is the next to want it.
- "Forget" on `/config` says the controllers are forgotten as soon as it is sent. It should
  wait for the second chip to say so: one was lost on 2026-12-14, sent down a link that had
  just dropped as the second chip restarted.
- The second chip still logs every advert from a gamepad it hears, and the reports' handles
  and properties when one connects (`os/esp32/main/pads.cpp`). Quieten them once pairing has
  been tried with more controllers.
- Not yet tried: a second controller, switching one off and on with the new bond, and the
  sticks and triggers on the knob.

## The knob's hangs of 2026-12-21

- **One way to hang is found and mended, and whether it was the owner's is not known**
  (Knob OS 2026.12.7-b3, not released; 2026.12.6 as released has the fault). The web server
  is one task. A connection that asks for a large file and stops reading holds it for 12.5
  seconds, and eight of them for 100. The engine handed each message for a phone to the
  server's queue and waited for room (`CONFIG_HTTPD_QUEUE_WORK_BLOCKING`), so it stopped
  behind the server and the watchdog restarted the knob: the kept log said "The engine's
  task was handling a heartbeat, and had been for 9596 ms". The engine's messages now wait
  in an outbox of 48 (`os/main/phones.cpp`), a phone that finds no room is closed so that
  its page connects again, and that setting is off, because with it the server's task also
  waited on its own queue for ever (a stack trace: `httpd_req_cleanup` to
  `httpd_sess_trigger_close` to `httpd_queue_work`), which is a knob that is up and answers
  no page. Tried with 16 WebSockets listening and 8 connections that asked for
  `/card/console.pack` and never read: the knob stayed up, answered again when they had
  gone, and then took 26 new WebSockets. The owner's three hangs of 2026-12-21, on Knob OS
  2026.12.6-b3 in Pub Quiz with three phones, left no log, so they may have been something
  else: read `/log` after the next one.
- **A browser that stops reading still holds every page up**, for 12.5 seconds each, though
  the knob no longer hangs. The cure is to send files from a task of their own, or to give
  up on a connection sooner (`send_wait_timeout`, where a phone at the edge of the Wi-Fi's
  range must not be given up on). While the server is held, its log fills with ESP-IDF's
  "ctrl socket queue full", hundreds of lines.
- **The kept log's first line is spoilt**: about 64 bytes at its start are not text
  (`os/main/diag.cpp`). The rest reads.
- **Pages did not come back after the first of those restarts.** Every phone and the big
  screen said "Looking for the knob…" until the knob had been switched off and on twice. The
  knob's log of that run has no "Phone connected" in its first two minutes, though this
  computer read `/log` from it then, and Pub Quiz was started for the three seats that had
  come back with no phone behind them. After a switching on, the same phones connected
  within 16 seconds. One cause is found and mended (the console's 2026.12.6-b4,
  `web/table.js`): a page's wait for the knob began only when its socket opened, so a socket
  that a hung or starting knob took and never answered waited for ever. Safari on the
  owner's Mac held one such connection through two restarts of the knob. Shown with a
  server that never answers, in Chromium: one try before, and one every 12 seconds after.
  Not yet seen to cure it in Safari, where one waiting socket may also hold up every other
  tab's, which would explain all of them sticking: that is a guess.
- **Crash reports from knobs in the field** (owner, 2026-12-21: "knobs in the field will
  need a way to submit crash reports somehow"). The log of a run that crashed or hung is now
  on the card after the next start. What is missing is a way for it to reach us: nothing is
  sent anywhere, and a knob may never join a home network. To decide: whether the owner of
  a knob sends it from a phone, from the settings or About page, or the knob offers to on a
  home network, and what is taken out of it first, as the log names the home network and
  the people at the table.

## Before selling Knobs

- **Take the six franchise categories out of Trivia before any Knob is sold** (owner,
  2026-12-20, who said "probably" and has not decided to sell): the two Harry Potter, the
  two Friends and the two Gavin & Stacey ones, 353 of the 2,475 questions. They stay on the
  owner's own gift Knobs, so they move to the private repository. How Trivia would take
  categories from there has not been looked at. Questions about films and programmes in
  the general categories stay. Look at `finish-the-line` and `who-said-it` then too, for
  how much of a lyric or a script each quotes. Why: a category that is all one programme,
  under its name, is the nearest thing here to trading on someone else's work.

- **Get the board's and the battery's conformity documents before any Knob is sold**
  (2026-12-21): the CE and UKCA declarations with the test reports behind them, and the
  battery's UN38.3 report and safety data sheet. The owner has asked the supplier and has
  none yet. Gift Knobs are not affected.

## The prototype

- **The prototype can be archived.** It was retired on 2026-12-12, and on 2026-12-13 the owner
  dropped the last two things that lived only there, `embed.mjs` and
  `docs/firmware-release.md`: neither is coming over. Archiving it is the owner's to do.
