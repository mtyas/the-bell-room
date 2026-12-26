#pragma once

// The presets of version 1.2. They come after the first 24, so that the program numbers in saved projects stay right.
// Included by Presets.h.

namespace BellRoom
{

inline void addNewPresets(std::vector<PresetEntry>& list)
{
    using namespace ParamIDs;
    enum { AsForged, Handbells, Tower, Carillon, Chimes, Glasses, Sleigh, Cowbells, Bowls };
    enum { Handbell, Glass, Bronze, Tube, Bowl, Celesta, Gamelan, SleighBell, Gong, Custom };
    enum { Brass, Steel, Felt, Wood, Bead, Bow };
    enum { Single, Velocity, Wheel, Touch, Hybrid };
    enum { Wrist, Pendulum, Tremolo, Accelerando, DoubleTap };
    enum { Ring, LetVibrate, ThumbDamp, Pluck, Martellato, MartLift, Mallet, MutedMallet, Echo, TowerSwing, Gyro };
    enum { Room, Cathedral, Village, RingingChamber, Cistern };
    enum { Parlor, Chapel, Hall, Velvet };
    enum { XY, Ortf, Spaced, MidSide, Binaural };
    enum { Low, Band, High, Tilt };

    // Values may be whole numbers: every one of them is a control's own unit
    using Values = std::vector<std::pair<const char*, double>>;
    auto add = [&list](const char* category, const char* name, const char* material, int set, const Values& values, const char* note)
    {
        std::map<std::string, float> all;
        for (const auto& [id, value] : values)
            all[id] = static_cast<float>(value);
        if (set != AsForged)
            all.merge(getBellSetValues(set)); // what is in "values" wins
        list.push_back({ name, category, material, std::move(all), note });
    };
    auto levels = [](Values values, std::array<double, 8> partials)
    {
        for (size_t i = 0; i < 8; ++i)
            values.push_back({ partialIDs[i], partials[i] });
        return values;
    };

    // ---- Handbells
    add("Handbells", "Bright Table", "brass", Handbells, { { shakeSource, Velocity }, { shakeMaxCount, 6 }, { clapperType, Brass }, { clapperLevel, 70 }, { reverbMix, 24 }, { sympBells, 25 } },
        "A full octave on the table, struck with a lively brass clapper. Hard keys shake.");
    add("Handbells", "Steel Clappers", "brass", AsForged, { { clapperType, Steel }, { clapperLevel, 85 }, { sampleMix, 45 }, { brightness, 68 }, { modalDecay, 5 }, { reverbMix, 26 }, { micDistance, 0.7 } },
        "Every stroke starts with a hard, bright tick. Impact sets how much.");
    add("Handbells", "Felt Choir", "brass", Handbells, { { shakeSource, Single }, { clapperType, Felt }, { clapperLevel, 45 }, { sampleMix, 30 }, { brightness, 38 }, { attackMs, 7 }, { sympBells, 45 }, { reverbMix, 42 }, { reverbSize, 72 }, { reverbDecay, 3.6 } },
        "Soft and round, with the other bells answering.");
    add("Handbells", "Wrist Shakes on the Wheel", "brass", Handbells, { { shakeSource, Wheel }, { shakeAlgo, Wrist }, { shakeRate, 8 }, { shakeIntensity, 90 }, { shakeHumanize, 30 }, { clapperLevel, 55 }, { reverbMix, 30 } },
        "Hold a chord and raise the mod wheel: every bell is shaken for as long as it is up.");
    add("Handbells", "Martellato on Foam", "brass", Handbells, { { masterGain, 90 }, { technique, Martellato }, { clapperType, Brass }, { clapperLevel, 60 }, { reverbMix, 16 }, { roomSurface, Velvet }, { micDistance, 0.8 } },
        "Struck on the padded table: a short note and a soft thud.");
    add("Handbells", "Mart Lift", "brass", Handbells, { { masterGain, 92 }, { technique, MartLift }, { clapperType, Brass }, { clapperLevel, 55 }, { reverbMix, 32 }, { sympBells, 30 } },
        "Struck on the table and lifted at once, so the bell opens up after the thud.");
    add("Handbells", "Echoes on the Table", "brass", Handbells, { { technique, Echo }, { clapperLevel, 50 }, { modalDecay, 7 }, { sampleDecay, 7 }, { reverbMix, 28 } },
        "The ringing bell touches the table on every half beat of the song.");
    add("Handbells", "Gyro Handbells", "brass", Handbells, { { technique, Gyro }, { modalDecay, 8 }, { sampleDecay, 8 }, { stereoWidth, 130 }, { reverbMix, 40 }, { reverbSize, 78 }, { reverbDecay, 3.8 } },
        "Long notes that turn in the air.");

    // ---- Tower and ringing
    add("Tower and ringing", "Sunday Rounds", "bronze", Tower, { { ringMethod, 2 }, { ringStart, 1 }, { ringGap, 230 }, { ringTenor, 48 }, { space, Village }, { reverbMix, 34 }, { micDistance, 4 } },
        "Hold one key and eight bells ring down the scale, with that key as the tenor.");
    add("Tower and ringing", "Plain Bob Minor", "bronze", Tower, { { masterGain, 68 }, { ringMethod, 6 }, { ringStart, 1 }, { ringGap, 210 }, { ringStriking, 22 }, { space, RingingChamber }, { reverbMix, 38 }, { micDistance, 2.6 } },
        "Change ringing on six for as long as a key is held, heard from the ringing chamber.");
    add("Tower and ringing", "Cambridge from the Churchyard", "bronze", Tower, { { ringMethod, 19 }, { ringStart, 1 }, { ringGap, 200 }, { reverbSize, 100 }, { micDistance, 6 }, { micFar, 8 }, { roomSurface, Chapel }, { reverbMix, 55 }, { reverbDecay, 4.5 }, { masterGain, 90 } },
        "Cambridge Surprise Major from 14 metres away.");
    add("Tower and ringing", "Handbell Stedman", "brass", Handbells, { { ringMethod, 15 }, { ringStart, 1 }, { ringGap, 170 }, { ringStriking, 10 }, { clapperType, Brass }, { clapperLevel, 60 }, { reverbMix, 22 } },
        "Stedman Triples on handbells, close by.");
    add("Tower and ringing", "Hunting in Sixteenths", "crystal", Glasses, { { ringMethod, 4 }, { ringStart, 1 }, { ringSync, 1 }, { ringDiv, 3 }, { ringStriking, 0 }, { clapperLevel, 60 }, { reverbMix, 30 }, { reverbShimmer, 20 } },
        "Plain hunt on glasses in time with the song: an arpeggiator with 350 years behind it.");
    add("Tower and ringing", "Great Tenor", "bronze", Tower, { { baseOctave, -1 }, { shakeSource, Single }, { technique, TowerSwing }, { clapperType, Steel }, { clapperLevel, 70 }, { modalDecay, 12 }, { space, Cathedral }, { reverbMix, 36 }, { micDistance, 3.5 } },
        "One huge bell swinging slowly. Play it low.");
    add("Tower and ringing", "Fire Alarm Tower", "bronze", Tower, { { masterGain, 60 }, { shakeSource, Velocity }, { shakeAlgo, Accelerando }, { shakeRate, 6 }, { shakeMaxCount, 14 }, { shakeTaper, 20 }, { clapperType, Steel }, { clapperLevel, 95 }, { saturation, 28 }, { space, RingingChamber }, { reverbMix, 26 } },
        "Struck faster and faster. A light key gives a single stroke.");

    // ---- Carillon and chimes
    add("Carillon and chimes", "Market Square", "bronze", Carillon, { { masterGain, 100 }, { shakeSource, Single }, { clapperType, Steel }, { clapperLevel, 60 }, { reverbSize, 90 }, { roomSurface, Hall }, { micDistance, 6 }, { micFar, 3 }, { reverbMix, 38 }, { reverbDecay, 3 } },
        "A carillon heard across the square, with crisp clappers.");
    add("Carillon and chimes", "Major-Third Carillon", "bronze", Carillon, { { shakeSource, Single }, { tierceTune, 1 }, { clapperLevel, 50 }, { reverbMix, 32 }, { space, Village } },
        "Bells cast with a major third, so that major chords sound clean.");
    add("Carillon and chimes", "Practice Keyboard", "bronze", Carillon, { { shakeSource, Single }, { clapperType, Wood }, { clapperLevel, 75 }, { modalDecay, 2.2 }, { sampleDecay, 1.5 }, { handDamp, 60 }, { roomSurface, Parlor }, { reverbMix, 14 }, { micDistance, 0.6 } },
        "The small bells in the player's cabin: dry, woody and quick.");
    add("Carillon and chimes", "Orchestral Chimes", "brass", Chimes, { { masterGain, 98 }, { shakeSource, Single }, { clapperType, Wood }, { clapperLevel, 65 }, { roomSurface, Hall }, { reverbMix, 34 }, { reverbSize, 80 }, { reverbDecay, 3.2 }, { micConfig, Spaced }, { micDistance, 3 } },
        "Tubular bells at the back of the stage, struck with a rawhide hammer.");
    add("Carillon and chimes", "Midnight Clock", "bronze", Chimes, { { baseOctave, -1 }, { shakeSource, Single }, { clapperType, Felt }, { clapperLevel, 70 }, { humLevel, 120 }, { modalDecay, 10 }, { filterMode, Tilt }, { filterCutoff, 900 }, { filterTilt, -40 }, { reverbMix, 30 } },
        "A tall clock in a dark hallway. The tilt takes the highs down and lifts the lows.");
    add("Carillon and chimes", "Doorbell", "brass", Chimes, { { masterGain, 98 }, { shakeSource, Velocity }, { shakeAlgo, DoubleTap }, { shakeRate, 2 }, { shakeMaxCount, 2 }, { clapperType, Felt }, { clapperLevel, 40 }, { modalDecay, 1.8 }, { reverbMix, 8 }, { roomSurface, Parlor }, { stereoWidth, 50 } },
        "Two friendly notes in the hall.");

    // ---- Glass and crystal
    add("Glass and crystal", "Beads on Glasses", "crystal", Glasses, { { shakeSource, Single }, { clapperType, Bead }, { clapperLevel, 90 }, { sampleMix, 15 }, { reverbMix, 30 }, { reverbShimmer, 12 } },
        "Glass beads that hop on the rim: listen for the two little bounces after each stroke.");
    add("Glass and crystal", "Glass Harmonica", "crystal", Glasses, { { masterGain, 88 }, { shakeSource, Single }, { clapperType, Bow }, { attackMs, 220 }, { clapperLevel, 30 }, { sampleMix, 0 }, { modalDecay, 9 }, { handDamp, 45 }, { warbleDepth, 40 }, { warbleRate, 4.5 }, { reverbMix, 45 }, { reverbSize, 80 }, { reverbDecay, 4.5 } },
        "Wet fingers on the rims of glasses. Slow notes.");
    add("Glass and crystal", "Ice Lantern", "crystal", AsForged, { { masterGain, 98 }, { materialPreset, Glass }, { sampleBank, 1 }, { sampleMix, 35 }, { clapperType, Bead }, { clapperLevel, 65 }, { inharmonicity, 1.12 }, { brightness, 82 }, { filterMode, Tilt }, { filterCutoff, 1800 }, { filterTilt, 45 }, { reverbMix, 48 }, { reverbDecay, 5 }, { reverbShimmer, 40 } },
        "Cold and thin, tilted towards the highs.");
    add("Glass and crystal", "Goblet under Pressure", "crystal", Glasses, { { masterGain, 90 }, { shakeSource, Touch }, { shakeAlgo, Tremolo }, { shakeRate, 12 }, { shakeIntensity, 85 }, { clapperLevel, 35 }, { reverbMix, 36 } },
        "Press into a held key and the glass starts to tremble. For keyboards with aftertouch.");
    add("Glass and crystal", "Chandelier", "crystal", AsForged, levels({ { materialPreset, Glass }, { sampleMix, 10 }, { shakeSource, Velocity }, { shakeAlgo, Pendulum }, { shakeRate, 13 }, { shakeMaxCount, 14 }, { shakeHumanize, 60 }, { clapperType, Bead }, { clapperLevel, 75 }, { inharmonicity, 1.25 }, { modalDecay, 1.6 }, { warbleDepth, 60 }, { warbleRate, 6 }, { stereoWidth, 145 }, { reverbMix, 38 } }, { 0, 70, 55, 60, 70, 60, 50, 40 }),
        "Hundreds of small drops touched by a draught. Hard keys set off more of them.");
    add("Glass and crystal", "Music Box in a Snow Globe", "celestial", AsForged, { { masterGain, 90 }, { materialPreset, Celesta }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Steel }, { clapperLevel, 45 }, { baseOctave, 1 }, { modalDecay, 2.4 }, { warbleDepth, 8 }, { reverbMix, 34 }, { reverbShimmer, 30 }, { micConfig, Binaural } },
        "A tiny steel comb with a halo above it.");

    // ---- Mallets
    add("Mallets", "Warm Celesta", "sleigh_silver", AsForged, { { masterGain, 98 }, { materialPreset, Celesta }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Felt }, { clapperLevel, 35 }, { brightness, 60 }, { modalDecay, 2.6 }, { handDamp, 70 }, { reverbMix, 24 }, { roomSurface, Hall } },
        "Felt hammers on steel plates.");
    add("Mallets", "Wooden Glock", "brass", AsForged, { { masterGain, 96 }, { materialPreset, Tube }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Wood }, { clapperLevel, 85 }, { baseOctave, 1 }, { modalDecay, 1.8 }, { hfDamp, 30 }, { reverbMix, 18 } },
        "A glockenspiel with wooden beaters: a clear \"tock\" at the front.");
    add("Mallets", "Gamelan Pair", "tibetan_gold", AsForged, { { masterGain, 88 }, { materialPreset, Gamelan }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Wood }, { clapperLevel, 60 }, { warbleDepth, 100 }, { warbleRate, 6.8 }, { modalDecay, 5.5 }, { handDamp, 55 }, { stereoWidth, 130 }, { reverbMix, 22 } },
        "Two instruments tuned a little apart, beating against each other.");
    add("Mallets", "Muted Mallet Pulse", "brass", Handbells, { { masterGain, 94 }, { technique, MutedMallet }, { clapperLevel, 40 }, { sampleMix, 25 }, { stereoWidth, 80 }, { reverbMix, 12 }, { roomSurface, Velvet } },
        "Short, dark and dry. Good for patterns.");
    add("Mallets", "Double-Tap Metal", "tibetan_gold", AsForged, { { materialPreset, Gamelan }, { sampleMix, 0 }, { shakeSource, Velocity }, { shakeAlgo, DoubleTap }, { shakeSync, 1 }, { shakeDiv, 1 }, { shakeMaxCount, 6 }, { clapperType, Steel }, { clapperLevel, 70 }, { modalDecay, 1.4 }, { handDamp, 50 }, { reverbMix, 18 } },
        "Every stroke bounces once, in time with the song.");
    add("Mallets", "Vibes in the Next Room", "sleigh_silver", AsForged, { { materialPreset, Tube }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Felt }, { inharmonicity, 0.9 }, { dopplerAmount, 75 }, { dopplerRate, 4.6 }, { dopplerMix, 90 }, { modalDecay, 6 }, { handDamp, 80 }, { filterMode, Tilt }, { filterCutoff, 1200 }, { filterTilt, -35 }, { reverbMix, 32 } },
        "Soft mallets with a turning tremolo, heard through the wall.");

    // ---- Bowls and gongs
    add("Bowls and gongs", "Temple Bowl, Wood", "tibetan_gold", Bowls, { { shakeSource, Single }, { clapperType, Wood }, { clapperLevel, 60 }, { reverbMix, 28 } },
        "A singing bowl struck with the bare stick.");
    add("Bowls and gongs", "Temple Bowl, Rubbed", "tibetan_gold", Bowls, { { shakeSource, Single }, { clapperType, Bow }, { attackMs, 420 }, { clapperLevel, 25 }, { sampleMix, 0 }, { modalDecay, 12 }, { warbleDepth, 80 }, { warbleRate, 1.1 }, { reverbMix, 40 }, { reverbDecay, 5 } },
        "The stick runs round the rim and the bowl begins to sing.");
    add("Bowls and gongs", "Deep Gong", "dark_iron", AsForged, { { materialPreset, Gong }, { baseOctave, -1 }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Felt }, { clapperLevel, 80 }, { humLevel, 130 }, { inharmonicity, 1.2 }, { pitchDrop, -30 }, { modalDecay, 12 }, { warbleDepth, 70 }, { warbleRate, 0.9 }, { reverbMix, 40 }, { reverbSize, 90 }, { reverbDecay, 6 } },
        "A heavy beater on a large gong. The pitch sinks as it opens.");
    add("Bowls and gongs", "Water Gong", "dark_iron", AsForged, { { materialPreset, Gong }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Felt }, { pitchDrop, 50 }, { dopplerAmount, 100 }, { dopplerRate, 0.8 }, { dopplerMix, -70 }, { modalDecay, 9 }, { space, Cistern }, { reverbMix, 40 } },
        "Dipped in water while it rings, so that the pitch bends.");
    add("Bowls and gongs", "Bowls in a Circle", "tibetan_gold", Bowls, { { masterGain, 66 }, { shakeSource, Single }, { sympBells, 90 }, { clapperType, Felt }, { clapperLevel, 45 }, { stereoWidth, 150 }, { micConfig, Binaural }, { micDistance, 0.5 }, { reverbMix, 34 }, { reverbDecay, 4.2 } },
        "You sit in the middle: strike one and the others answer. For headphones.");

    // ---- Sleigh and percussion
    add("Sleigh and percussion", "Sleigh Ride", "sleigh_silver", Sleigh, { { shakeSource, Velocity }, { shakeAlgo, Pendulum }, { shakeRate, 11 }, { shakeMaxCount, 10 }, { shakeIntensity, 90 }, { shakeHumanize, 45 }, { reverbMix, 16 } },
        "A strap of sleigh bells, shaken.");
    add("Sleigh and percussion", "Sleigh on the Beat", "sleigh_silver", Sleigh, { { shakeSource, Velocity }, { shakeAlgo, Tremolo }, { shakeSync, 1 }, { shakeDiv, 1 }, { shakeMaxCount, 16 }, { shakeIntensity, 100 }, { shakeTaper, 0 }, { reverbMix, 12 } },
        "Eighth notes in time with the song, for as long as the key asks for them.");
    add("Sleigh and percussion", "Alpine Herd", "dark_iron", Cowbells, { { shakeSource, Velocity }, { shakeAlgo, Pendulum }, { shakeRate, 4 }, { shakeHumanize, 70 }, { shakeMaxCount, 7 }, { clapperType, Steel }, { clapperLevel, 65 }, { reverbSize, 100 }, { micDistance, 6 }, { micFar, 5 }, { reverbMix, 30 }, { masterGain, 90 } },
        "Cows on the other side of the meadow.");
    add("Sleigh and percussion", "Studio Cowbell", "dark_iron", Cowbells, { { shakeSource, Single }, { clapperType, Wood }, { clapperLevel, 95 }, { modalDecay, 0.35 }, { saturation, 30 }, { reverbMix, 0 }, { micDistance, 0.4 }, { stereoWidth, 30 } },
        "Dry, close and hit with a stick.");
    add("Sleigh and percussion", "Finger Cymbals", "sleigh_silver", AsForged, levels({ { materialPreset, SleighBell }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Steel }, { clapperLevel, 80 }, { baseOctave, 1 }, { modalDecay, 4 }, { hfDamp, 15 }, { warbleDepth, 45 }, { warbleRate, 9 }, { reverbMix, 22 } }, { 0, 60, 30, 100, 90, 80, 60, 50 }),
        "A pair of small cymbals touched together.");
    add("Sleigh and percussion", "Anvil", "dark_iron", AsForged, levels({ { materialPreset, Custom }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Steel }, { clapperLevel, 100 }, { inharmonicity, 1.45 }, { modalDecay, 0.9 }, { hfDamp, 20 }, { saturation, 40 }, { filterMode, High }, { filterCutoff, 350 }, { roomSurface, Chapel }, { reverbMix, 20 } }, { 0, 60, 80, 100, 110, 100, 90, 70 }),
        "Steel on steel in a stone workshop.");

    // ---- Swells and air
    add("Swells and air", "Bowed Bronze", "bronze", AsForged, { { masterGain, 88 }, { materialPreset, Bronze }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Bow }, { attackMs, 300 }, { clapperLevel, 35 }, { modalDecay, 10 }, { sympathy, 50 }, { reverbMix, 45 }, { reverbSize, 85 }, { reverbDecay, 5 } },
        "A bow drawn over the rim of a church bell.");
    add("Swells and air", "Shimmer Halo", "celestial", AsForged, { { materialPreset, Glass }, { sampleMix, 0 }, { shakeSource, Single }, { clapperType, Bow }, { attackMs, 140 }, { clapperLevel, 20 }, { modalDecay, 8 }, { stereoWidth, 140 }, { reverbMix, 65 }, { reverbSize, 95 }, { reverbDecay, 8 }, { reverbShimmer, 70 } },
        "An octave above floats in the tail of the room.");
    add("Swells and air", "Tide of Bells", "celestial", Carillon, { { masterGain, 62 }, { shakeSource, Hybrid }, { shakeAlgo, Tremolo }, { shakeRate, 14 }, { shakeIntensity, 80 }, { clapperType, Felt }, { attackMs, 45 }, { modalDecay, 8 }, { sympathy, 60 }, { reverbMix, 55 }, { reverbDecay, 7 }, { reverbSize, 90 } },
        "Rolled bells that swell with the wheel or with pressure.");
    add("Swells and air", "Breath of a Cistern", "dark_iron", Bowls, { { shakeSource, Single }, { clapperType, Bow }, { attackMs, 600 }, { clapperLevel, 60 }, { sampleMix, 0 }, { modalDecay, 12 }, { space, Cistern }, { reverbMix, 60 }, { filterMode, Low }, { filterCutoff, 2600 }, { filterVel, 80 } },
        "Very slow. Harder keys open it up.");
    add("Swells and air", "Slow Swing", "brass", AsForged, { { materialPreset, Bronze }, { sampleMix, 25 }, { shakeSource, Single }, { technique, TowerSwing }, { clapperType, Felt }, { attackMs, 60 }, { modalDecay, 10 }, { sympathy, 40 }, { reverbMix, 45 }, { reverbDecay, 5.5 }, { reverbSize, 85 } },
        "Bells swinging past at arm's length.");

    // ---- Film and shadows
    add("Film and shadows", "Bell in the Fog", "dark_iron", Tower, { { baseOctave, -1 }, { shakeSource, Single }, { clapperType, Felt }, { clapperLevel, 60 }, { filterMode, Tilt }, { filterCutoff, 700 }, { filterTilt, -55 }, { reverbSize, 100 }, { micDistance, 6 }, { micFar, 11 }, { roomSurface, Hall }, { reverbMix, 70 }, { reverbDecay, 7 }, { masterGain, 74 } },
        "Seventeen metres away, with nothing left of the highs.");
    add("Film and shadows", "Clockwork Dread", "dark_iron", AsForged, { { masterGain, 98 }, { materialPreset, Gong }, { sampleMix, 0 }, { shakeSource, Velocity }, { shakeAlgo, Tremolo }, { shakeSync, 1 }, { shakeDiv, 3 }, { shakeMaxCount, 16 }, { shakeTaper, 40 }, { clapperType, Steel }, { clapperLevel, 75 }, { inharmonicity, 1.3 }, { modalDecay, 0.7 }, { filterMode, Band }, { filterCutoff, 1400 }, { filterRes, 45 }, { saturation, 35 }, { reverbMix, 24 } },
        "A mechanism that ticks louder and louder.");
    add("Film and shadows", "Haunted Minor", "dark_iron", Tower, { { masterGain, 52 }, { shakeSource, Wheel }, { shakeAlgo, Pendulum }, { tierceTune, -1 }, { inharmonicity, 1.07 }, { pitchDrop, -40 }, { warbleDepth, 80 }, { warbleRate, 0.7 }, { filterMode, Tilt }, { filterCutoff, 1500 }, { filterTilt, -25 }, { space, Cathedral }, { reverbMix, 45 } },
        "An old bell, out of tune with itself.");
    add("Film and shadows", "Falling Stars", "celestial", Glasses, { { shakeSource, Velocity }, { shakeAlgo, Accelerando }, { shakeRate, 10 }, { shakeMaxCount, 16 }, { shakeIntensity, 95 }, { shakeTaper, -70 }, { clapperType, Bead }, { clapperLevel, 60 }, { pitchDrop, -50 }, { stereoWidth, 150 }, { reverbMix, 50 }, { reverbDecay, 5 }, { reverbShimmer, 45 } },
        "Each key scatters a handful of glass that speeds up and fades.");
    add("Film and shadows", "Ship's Bell at Night", "brass", AsForged, { { sampleMix, 70 }, { shakeSource, Velocity }, { shakeAlgo, DoubleTap }, { shakeRate, 3 }, { shakeMaxCount, 2 }, { clapperType, Steel }, { clapperLevel, 80 }, { modalDecay, 5 }, { dopplerAmount, 60 }, { dopplerRate, 0.4 }, { filterMode, Low }, { filterCutoff, 7000 }, { reverbMix, 26 }, { reverbPredelay, 60 } },
        "Two strokes on deck, swaying with the waves.");
}

} // namespace BellRoom
