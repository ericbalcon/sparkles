// Manual texts (English, like the panel). Ranges and defaults come from src/index.html, preset settings from src/presets.js.
exports.reverb={
length:["How long the reverb tail lasts: the time it takes to drop by 60 dB.","Below 1 s you place the sound in a room. From 2 to 5 s you support it. Above 8 s the reverb becomes a pad. At the right end stop, <b>Infinite</b>: the tail never fades, and whatever you play is added to it."],
tone:["Brightness of the reverb. To the left the highs die quickly and the sound is dark; to the right they last.","Turn it down when the reverb hisses on vocals or cymbals. It also shapes the Fragment glint, which replays the tail."],
size:["Size of the space: spreads or tightens all the internal echoes without changing Length.","Small is dense and slightly coloured. Large is wide and airy. Turn it while the tail is ringing and the pitch slides like a tape slowing down, an effect in its own right."],
predelay:["Gap between the direct sound and the start of the reverb.","At 20 to 40 ms the attack stands clear. At 60 to 100 ms a vocal stays in front even with a long tail."],
shimmer:["How much of the tail is transposed and sent back into the reverb. Each pass climbs one more step: that is the shimmer halo.","20 to 30 % is enough for a reflection. At 100 % the reverb turns into an organ. Set the interval with Shimmer pitch."],
lowcut:["Removes low frequencies going into the reverb. The direct sound keeps its own.","120 to 250 Hz to clear up a mix, 20 to 40 Hz for drones."],
drift:["Makes the tail wander slowly, like a tape with wow.","5 to 20 % takes away the metallic edge. Above 50 % the tuning clearly floats. The effect is about twice as strong with Tape."],
duck:["The effect steps back while you play and rises again in the gaps.","50 to 70 % on a vocal or a solo: the words stay clear and the reverb arrives between phrases. It lowers the reverb and the rain together."]};
exports.rain={
rate:["Average number of glints per second.","Below 3, you hear each glint on its own. Around 10, a light rain. Above 60, a continuous texture."],
decay:["How long a glint takes to die away. Each timbre reads it in its own way: a bell lasts longer, a water drop much less.","Short and fast gives rhythm. Long and slow gives pads. When too many long glints pile up, the engine holds the level back by itself."],
density:["How much of the spectrum is allowed to fall as rain.","To the left only the strongest notes produce glints, so the sound is very tuned. To the right almost every harmonic gets through, richer and more blurred."],
height:["Pitch of the glints relative to the notes in the tail, in octaves.","At 0 they double what you play. At +1 or +2 they sparkle above it. Each timbre has its own register: a glint that would leave it is brought back by octaves."],
gravity:["Pitch slide at the start of each glint. <b>Fall</b>: it starts higher and drops onto the note. <b>Rise</b>: it starts lower and climbs to it. <b>Still</b>: no slide.","20 to 40 feels supple, 100 sounds like a laser. With Fragment, Rise becomes the share of glints played backwards, and Fall does nothing."],
facets:["Richness of the overtones in each glint.","At 0 %, almost a pure tone. At 100 %, the full body of the timbre. It hardly changes Fragment."]};
exports.output={
rain:["Level of the rain of glints, added to the reverb.","At 0 %, diamondRain is a pure reverb. At 100 %, the glints move to the front."],
width:["Stereo width of the effect. The direct sound is not affected.","At 0 % the effect is mono and sits in a busy mix."],
mix:["Balance between the direct sound and the effect.","Up to 50 % the direct sound stays at full level and the effect rises beside it. Beyond that the direct sound fades. At 100 % only the effect is left."],
level:["Level of the effect alone, to bring up a shy reverb or hold back a loud one without touching Mix.","A soft limiter follows this knob, so the effect rounds off instead of clipping."]};
exports.spaces=[
["Hall","Large hall. Wide and even, it opens gently.","Piano, strings, pads"],
["Plate","Metal plate. Dense from the first instant, bright, with no sense of a room.","Vocals, snare, guitars"],
["Room","Small room. Close reflections, very direct start.","Drums, dry sounds, rhythms"],
["Spring","Amplifier spring. A bouncy “boing” and a narrow bandwidth.","Guitar, organ, dub"],
["Bloom","Swells for about three quarters of a second, then falls. The attack disappears.","Pads, transitions, ambient"],
["Tape","Long tape echoes, dark and slightly saturated, that wobble with Drift.","Lo-fi, dub, damaged sounds"]];
exports.shift=[["−12","One octave below","Deep, trembling mass"],["+5","A fourth above","Suspended, slightly strange halo"],["+7","A fifth above","Organ colour"],["+12","One octave above","The classic shimmer"],["+19","One octave and a fifth above","Very high, crystalline"]];
exports.glints=[
["Glass","Blade of glass: sharp attack, inharmonic partials that die quickly.","220 Hz to 11 kHz","Same as Decay"],
["Bell","Bell, with its hum one octave lower and a minor third.","160 Hz to 3.5 kHz","1.5 times Decay"],
["String","Plucked string, true harmonics, the body of a harp.","82 Hz to 2.6 kHz","0.7 times Decay"],
["Air","Tuned breath that swells before it fades.","110 Hz to 5 kHz","1.3 times Decay"],
["Fragment","A slice of the reverb itself, replayed at its own pitch, an octave up or down, forwards or backwards.","Within one octave of the note","0.12 to 0.7 s"],
["Water","Short drop that rises in pitch, “bloop”.","260 Hz to 2.4 kHz","About one sixth of Decay"],
["Dust","Speck of dust, a barely tuned vinyl crackle.","900 Hz to 9 kHz","About 2 % of Decay"],
["Choir","Voice singing “ah”, slow attack and vibrato.","110 to 700 Hz","1.6 times Decay"]];
exports.patterns=[
["scatter","Scatter","At random, like real rain. Rate sets the average."],
["pulse","Pulse","One glint at a perfectly regular interval. At 8 per second, sixteenth notes at 120 BPM."],
["clusters","Clusters","Tight groups of 4 to 11 glints, then silence. Rate keeps the same average."],
["climb","Climb","Rising arpeggio through the notes of the chord, over two octaves around Height."],
["fall","Fall","The same arpeggio, going down."]];
exports.presets={
"Cut glass":["The starting sound. A 5 s hall, a discreet shimmer and a rain of glass one to two octaves above your playing.","Lower Rate to 4 to hear each glint."],
"Frozen lake":["Infinite reverb, very high shimmer and a few long glass glints. Everything you play stays.","Play three notes, then stop. Bring Length back to about 10 s to empty it."],
"Dark hall":["Large, dark 8 s hall without rain. It carries without shining.","Raise Rain to 30 % with Choir to give it life."],
"Vocal plate":["Bright plate, long pre-delay and Duck at 65 %: the vocal stays in front, the reverb fills the breaths.","Set Duck while listening to the ends of phrases."],
"Garage spring":["Amplifier spring, short and nervous.","Put it on drums and push Mix to 50 %."],
"Tight room":["Small half-second room. You do not hear it, you feel that the sound is somewhere.","Size at 0.50 for a cupboard, at 1.50 for a studio."],
"Clockwork":["Plucked strings at 8 per second in a dry room. The reverb becomes a sequencer.","Change chords: the machine follows."],
"Climbing harp":["A harp climbing through the chord you hold, on a plate.","Switch Pattern to Fall to send it back down."],
"Falling bells":["Slow falling bells, 3 per second, in a large hall.","Rate at 1.5 and Length at 10 s for distant chimes."],
"Machine pulse":["Very short glass ticks, 16 per second, each with a drop in pitch. Electronic and dry.","Turn Height slowly while it plays."],
"Choir bloom":["A choir rises behind the sound and falls away. The attack of the reverb is gone.","Play held chords and leave two beats of silence."],
"Breath":["Reverb made of breath: notes of air that swell and pass.","Mix at 100 % to keep only the wind."],
"Temple":["Rare bells, less than one per second, in a 14 s space.","A single low note is enough."],
"Sub ritual":["Shimmer one octave down, all low end, no rain. The floor shakes.","Listen on headphones or on a system that goes low."],
"Organ fifths":["Each note stacks fifths until it becomes an organ.","Play one note at a time: the chords come by themselves."],
"Classic shimmer":["The big octave halo, without glints, with a softened attack.","Shimmer at 50 % to use it behind a guitar."],
"Radio dust":["Dust and crackle around a short, narrow tape. An old radio set.","Rate at 100 for a vinyl storm."],
"Broken tape":["Pieces of tape come back, some of them reversed, and the pitch floats.","Drift at 80 % to break it completely."],
"Shattered":["The tail breaks into bursts of clean slices, at pitch or an octave away, on a 2 s plate.","Pattern on Pulse for a steady stutter."],
"Reverse memory":["Scraps of what you just played return backwards, one octave higher.","Play a short phrase, then wait for the answer."],
"Water cave":["Clusters of low drops in a cave.","Rate at 3 for a leak, at 30 for a downpour."],
"Init":["Blank page: a 3 s hall, no shimmer, no rain.","Start here to build your own sound."]};
exports.recipes=[
["A vocal that stays in front","Vocal plate",["Set Mix between 20 and 30 %.","Raise Duck until the words are clear again.","Set Pre-delay between 60 and 100 ms, longer for slow tempos."]],
["A pad from a single chord","Choir bloom",["Play the chord and let the reverb swell.","Click Freeze the tail at the peak.","Play on top: the pad holds, your playing stays dry. Click again to let it fade."]],
["An arpeggio without a sequencer","Climbing harp",["Hold two to four notes.","Set Rate: 8 per second gives sixteenth notes at 120 BPM, 6 at 90 BPM.","Lower Density if the arpeggio picks up too many notes."]],
["A reversed answer","Reverse memory",["Play a short phrase and stop.","Turn Gravity: Rise 100 reverses everything, Rise 50 every other glint on average.","Push Mix above 65 % to bring the answer forward."]],
["Drums in a real room","Tight room",["Put diamondRain on a drum track.","Keep Length below 0.8 s and Low cut above 90 Hz.","For dirt: Rain at 40 %, Glint on Dust, Pattern on Clusters."]],
["An endless drone","Sub ritual",["Push Length to Infinite.","Play one note, then another a fifth higher.","Turn Size very slowly: the whole mass slides."]],
["Rain that follows the harmony","Cut glass",["Lower Density to about 15 %: only the notes you play produce glints.","Set Height to +1.0 oct and Gravity to Still.","Lengthen Decay until the glints touch."]],
["A texture on its own, for sampling","Water cave",["Set Mix to 100 %: the direct sound disappears.","Feed it any sound, even speech.","Change Glint while it plays: the source stays the same."]]];
exports.trouble=[
["The plug-in is not in the list","Rescan the plug-ins. In Logic: settings, Plug-in Manager, select diamondRain, Reset & Rescan Selection. On Windows, check that the whole diamondRain.vst3 folder is in Common Files, VST3."],
["A red line at the bottom of the panel","The panel met an error; the sound is not affected. The details are in Documents, TripperMusic, diamondRain, ui-errors.txt. Send that file to support."],
["I hear my sound but no effect","Bypass may be on. If not, look at Mix and Wet level."],
["No glints","Rain is at 0 % in the pure reverbs and in Init. Glints are born from the tail, so something has to play first. With Clusters, silences are normal."],
["Freeze holds nothing","It keeps the tail that is present when you click. Play first, click next."],
["My playing no longer enters the reverb","Freeze the tail is on. Click it again."],
["Turning Height changes nothing","The timbre has a limited register, especially Choir (110 to 700 Hz) and Fragment (one octave). Switch to Glass."],
["Crackles or dropouts","Lower Rate or Decay and raise the buffer size of your music software. Spring needs more processing than the other Spaces."],
["My presets are gone","Check the folder TripperMusic/diamondRain/Presets in Documents. In the browser page, they live in the browser: import your exported file again."],
["The effect sounds twice","Mix is below 100 % on a send track, so the direct sound passes too. Set Mix to 100 %."],
["“That file is not a diamondRain preset file.”","The chosen file is not a diamondRain export."],
["In the browser page: no sound","Click Play or a key first. If a message says the sound engine stopped, reload the page."]];
