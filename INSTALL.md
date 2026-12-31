# Installing diamondRain

## macOS (Intel and Apple Silicon, macOS 10.13 or later)

1. Unzip the download and open `diamondRain.pkg`.
2. The installer is not notarised by Apple yet, so macOS may refuse to open it at first:
   - macOS 14 or earlier: right-click (or Control-click) `diamondRain.pkg` > Open, then Open again.
   - macOS 15 or later: try to open it once, then go to System Settings > Privacy & Security and click **Open Anyway**.
3. Follow the installer. It installs:
   - the Audio Unit to `/Library/Audio/Plug-Ins/Components/diamondRain.component`
   - the VST3 to `/Library/Audio/Plug-Ins/VST3/diamondRain.vst3`

   Older copies in your user `~/Library/Audio/Plug-Ins/` folders are removed so they don't hide the new version.
4. Logic Pro / GarageBand: Logic Pro > Settings > Plug-in Manager > select diamondRain, then Reset & Rescan Selection (only needed if it is not listed).
   Other hosts: rescan plug-ins.

If the Audio Unit still doesn't appear, open Terminal and run:

```
sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/Components/diamondRain.component
killall -9 AudioComponentRegistrar
```

## Windows (64-bit)

1. Unzip the download.
2. Copy the `diamondRain.vst3` folder to `C:\Program Files\Common Files\VST3\`.
3. Rescan plug-ins in your host.

The interface uses Microsoft Edge WebView2, which is already installed on Windows 10 and 11.

## Your presets

They are saved in `Documents/TripperMusic/diamondRain/Presets/`, one file per preset, and appear in every project.

## Credits

Piano in the sound examples: Salamander Grand Piano by Alexander Holm, licensed CC BY 3.0 (https://creativecommons.org/licenses/by/3.0/), shortened and mixed.
