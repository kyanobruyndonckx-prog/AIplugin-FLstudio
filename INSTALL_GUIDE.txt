MCK RAINBOW KICK ENGINE  -  BEGINNER GUIDE
==========================================

STEP 1 - INSTALL THE PROGRAM YOU NEED
  Visual Studio 2022 Community (free)
  Download: https://visualstudio.microsoft.com/downloads/   (click "Free download" under Community)
  In the installer, tick the box "Desktop development with C++", then click Install.
  (This also installs CMake. You do NOT need to install anything else.)
  Restart your PC if it asks.

STEP 2 - UNZIP THE PROJECT
  Right-click MCK_RainbowKickEngine_Project.zip -> Extract All.
  Put it somewhere SHORT, e.g.  C:\MCK_RainbowKickEngine
  (avoid very long folder names and avoid OneDrive/Desktop).

STEP 3 - COMPILE (BUILD) THE VST3
  Make sure you are online (it downloads JUCE once).
  Double-click  build.bat
  Wait 5-15 minutes. A black window shows progress.
  At the end it says SUCCESS. If it says BUILD FAILED, copy the first line
  containing the word "error" and send it to me.

STEP 4 - WHERE THE FINISHED FILE IS
  C:\MCK_RainbowKickEngine\build\MCKRainbowKickEngine_artefacts\Release\VST3\MCK RAINBOW KICK ENGINE.vst3
  (It is a folder that ends in .vst3 - that is normal.)

STEP 5 - INSTALL IT
  Right-click  install_vst3.bat  ->  Run as administrator.
  It copies the plugin to:  C:\Program Files\Common Files\VST3
  (You can also copy the .vst3 folder there yourself.)

STEP 6 - MAKE FL STUDIO FIND IT
  1. Open FL Studio.
  2. Menu  OPTIONS -> Manage plugins.
  3. Check that C:\Program Files\Common Files\VST3 is in the plugin search paths
     (it is by default).
  4. Click  "Find installed plugins"  (the scan button).
  5. "MCK RAINBOW KICK ENGINE" should appear in the list. Click the star/tick so it is kept.
  (Menu names differ slightly between FL versions.)

STEP 7 - OPEN IT
  In the Channel Rack click the + button -> "MCK RAINBOW KICK ENGINE"
  (or Browser -> Plugin database -> Installed -> Generators / VST3).
  The plugin window opens.

STEP 8 - PLAY IT WITH MIDI
  - Click the keyboard / press your MIDI keyboard / draw notes in the Piano Roll.
  - Every note plays the kick. By default the pitch does NOT change with the key
    (Key Track is off). Turn "Key Track" on to play it like a melodic instrument
    (Root Note = the key that plays the original pitch; FL's C5 = 60).
  - "One-Shot" ON means the kick always plays fully even for short notes (recommended).

STEP 9 - MAKE YOUR RAINBOW KICK
  1. Pick a preset from the PRESET box (try "Classic Rainbow").
  2. Look at the 6 coloured strips (Red..Purple). Each has:
       FREQ   = the resting frequency of that colour (Hz)
       VOLUME = how loud that colour is (0 = off)
       PITCH  = how many octaves it sweeps down from (the "rainbow" zap)
       DIST   = distortion only on that colour
  3. Raise VOLUME on several colours, change their FREQ/PITCH, then use
     RAINBOW MIX and RB DECAY/RB PITCH DEC to shape the whole rainbow.
  4. Main kick body: FREQUENCY, PITCH START, PITCH DECAY, PITCH CURVE.
     Length: LENGTH / ATTACK / DECAY / RELEASE.
     Weight: SUB LAYER.  Click: PUNCH LAYER.
     Grit: DISTORTION, SATURATION, CLIPPER at the bottom.

STEP 10 - SAVE / LOAD YOUR OWN PRESETS
  Click SAVE (top right), type a name, press Save.
  Your presets appear under "My Presets" in the preset box.
  They are stored in:  %APPDATA%\MCK\RainbowKickEngine\Presets   (.mckpreset files)
  Back them up or share them by copying those files.
  DELETE removes the selected "My Presets" entry. < and > step through presets.
  Your current sound is also saved inside your FL Studio project automatically.

OPTIONAL - TEST WITHOUT FL STUDIO
  Double-click build_standalone_test.bat and run the .exe it creates.

TROUBLESHOOTING
  - FL does not show the plugin: re-run Find installed plugins; make sure the folder
    "MCK RAINBOW KICK ENGINE.vst3" is directly inside C:\Program Files\Common Files\VST3.
  - No sound: the plugin must be in a channel that is routed to a mixer track; check
    the Master knob (top right) and that a note is actually playing.
  - Build errors: send me the first "error" line.
