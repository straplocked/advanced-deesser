# Presets

Advanced De-Esser comes with 34 factory presets in 9 categories, and keeps your own next to them.
Click the preset name for the browser: search, categories, favourites, and a hint per preset.
The arrows next to the name step through the list.

## Your own presets

Everything is in the menu of the save button, and most of it also on a right-click in the browser.

| To | Do this |
|---|---|
| Save | **Save as...**, type a name, pick or type a category |
| Keep a change | **Save "name"**. Saving under a name you already used replaces that preset |
| Rename, delete | right-click the preset in the browser. A deleted preset goes to the trash |
| Share one | right-click, **Export "name"...**. **Export the current settings...** needs no saving first |
| Share or back up all | **Export all my presets...** puts them in one file |
| Import | drag files or folders onto the plugin window, or **Import presets...** |

Importing and exporting never change the sound that is playing. An imported preset never
overwrites one of yours: if the name is taken by a different sound it gets a number, and if
you already have the same sound it is skipped.

The same menu copies all settings to the clipboard, pastes them into another instance, and
makes them the start settings of new instances.

### Files

| Platform | Folder |
|---|---|
| macOS | `~/Library/Application Support/Advanced De-Esser/User Presets/` |
| Windows | `%APPDATA%/Advanced De-Esser/User Presets/` |
| Linux | `~/.config/Advanced De-Esser/User Presets/` |

Each preset is one XML file in the format of the plugin's state. Exported files are JSON and
hold one or many presets with their names and categories. Both can be imported.

## What a preset changes

A preset sets everything about how the de-esser reacts and sounds. The pans, monitoring
(Bypass, Delta, both Listen buttons), oversampling, the view and the external sidechain
switch stay as they are. With "Lock output" (save menu) the input and output level stay too.

## Factory presets

### Vocals (13)

| Preset | What it is for |
|---|---|
| Vocal Natural | A good start for any voice. Set how much with the Range. |
| Vocal Gentle | Only takes the edge off. |
| Vocal Firm | For a bright microphone or a sharp voice. |
| Vocal Every S Alike | Lowest threshold: quiet and loud "s" sounds lose the same. The Range does it all. |
| Vocal Deep Voice | The band starts lower, where a deep voice hisses. |
| Vocal High Voice | The band starts higher, above the brightness of the voice. |
| Vocal Keep The Attack | Short lookahead: the first moment of each "s" stays, so words stay clear. |
| Vocal Split Band | Turns down only the highs. For heavy settings that must not duck the voice. |
| Vocal Sh And Ch | Catches the lower "sh" and "ch" as well. |
| Before The Reverb | On the send, in front of a reverb or delay, so that it does not hiss. |
| After Heavy Compression | Compression pulls up every "s". This puts them back. |
| Backing Vocals Tight | Strong, so that stacked voices do not all hiss at once. |
| Rap Close Mic | Fast and firm for dense words. |

### Talk & Comedy (4)

| Preset | What it is for |
|---|---|
| Podcast Voice | Gentle and steady for talking. |
| Comedy Bit | Several people on open mics. |
| Phone Or Laptop Voice | For recordings that end early at the top. |
| Whisper | Whispering is nearly all "s": high band, short range. |

### Drums (3)

| Preset | What it is for |
|---|---|
| Hi-Hat Bleed Tamer | On the snare or tom mic: holds back the hat between hits. |
| Harsh Cymbals | For overheads: the crashes get softer, the rest stays. |
| E-Drums Bright Hats | On the stereo track of an electronic kit. |

### Guitars (4)

| Preset | What it is for |
|---|---|
| Guitar Pick Noise | Acoustic guitar: softens the click of the pick. |
| Guitar String Squeaks | Fingers sliding on wound strings. |
| Fizzy Distortion | Takes the fizz off an amp sim while it plays loud. |
| Bass Fret Clack | Fret noise and clacks on a bass. |

### Keys & Synths (2)

| Preset | What it is for |
|---|---|
| Synth Resonance Guard | Catches filter sweeps that get piercing. |
| Bright Keys | Electric pianos and organs with too much edge. |

### Buses (3)

| Preset | What it is for |
|---|---|
| Vocal Bus | All voices together. |
| Lead In The Middle | On a finished mix: works only on the middle, where the singer is. |
| Bright Sides | On a finished mix: only the sides, for wide cymbals and guitars. |

### Jams (1)

| Preset | What it is for |
|---|---|
| Jam Harshness | On a rough jam mix: rounds off cymbals and shouts. |

### Mastering (2)

| Preset | What it is for |
|---|---|
| Mastering Soft Top | Barely there. Lower the threshold until the loudest moments lose 1 or 2 dB. |
| Mastering High Limiter | A limiter for the highs only. Bring the brightness back with a shelf behind it. |

### Live (2)

| Preset | What it is for |
|---|---|
| Live Vocal No Delay | No latency, for monitoring and for the PA. |
| Live Vocal No Delay Split | No latency, and only the highs move. |
