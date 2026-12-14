#pragma once
// Faisca and Toothless' pet are separate instances: each has its own
// settings, mood, care, log, sounds, records and panel. A PetId says which
// one is meant; kPetKeys maps it to that pet's own settings, so no code
// reads one pet's option for the other.

enum PetId { kPetFaisca, kPetToothless, kPetIds };

using PetSettings = decltype(g_settings);

struct PetKeys {
    bool PetSettings::*on;
    bool PetSettings::*moodColor;
    bool PetSettings::*follow;
    bool PetSettings::*dance;
    bool PetSettings::*reacts;
    bool PetSettings::*reactAll;
    bool PetSettings::*care;
    bool PetSettings::*games;
    bool PetSettings::*askPlay;
    bool PetSettings::*sounds;
    bool PetSettings::*glow;
    bool PetSettings::*leak;
    int PetSettings::*color;
    int PetSettings::*ownColor;
    int PetSettings::*personality;
    int PetSettings::*busyLimit;
    int PetSettings::*size;
    int PetSettings::*carePace;
    int PetSettings::*soundVolume;
    std::wstring PetSettings::*name;
    std::wstring PetSettings::*soundList;
};

constexpr PetKeys kPetKeys[kPetIds] = {
    {
        &PetSettings::islandPet,
        &PetSettings::islandPetMoodColor,
        &PetSettings::islandPetFollow,
        &PetSettings::islandPetDance,
        &PetSettings::islandPetReacts,
        &PetSettings::islandPetReactAll,
        &PetSettings::islandPetCare,
        &PetSettings::islandPetGames,
        &PetSettings::islandPetAskPlay,
        &PetSettings::islandPetSounds,
        &PetSettings::islandPetGlow,
        &PetSettings::islandPetLeak,
        &PetSettings::islandPetColor,
        &PetSettings::islandPetOwnColor,
        &PetSettings::islandPetPersonality,
        &PetSettings::islandPetBusyLimit,
        &PetSettings::islandPetSize,
        &PetSettings::islandPetCarePace,
        &PetSettings::islandPetSoundVolume,
        &PetSettings::islandPetName,
        &PetSettings::islandPetSoundList,
    },
    {
        &PetSettings::islandToothlessPet,
        &PetSettings::islandToothlessPetMoodColor,
        &PetSettings::islandToothlessPetFollow,
        &PetSettings::islandToothlessPetDance,
        &PetSettings::islandToothlessPetReacts,
        &PetSettings::islandToothlessPetReactAll,
        &PetSettings::islandToothlessPetCare,
        &PetSettings::islandToothlessPetGames,
        &PetSettings::islandToothlessPetAskPlay,
        &PetSettings::islandToothlessPetSounds,
        &PetSettings::islandToothlessPetGlow,
        &PetSettings::islandToothlessPetLeak,
        &PetSettings::islandToothlessPetColor,
        &PetSettings::islandToothlessPetOwnColor,
        &PetSettings::islandToothlessPetPersonality,
        &PetSettings::islandToothlessPetBusyLimit,
        &PetSettings::islandToothlessPetSize,
        &PetSettings::islandToothlessPetCarePace,
        &PetSettings::islandToothlessPetSoundVolume,
        &PetSettings::islandToothlessPetName,
        &PetSettings::islandToothlessPetSoundList,
    },
};

bool PetOn(PetId pet) {
    return g_settings.*kPetKeys[pet].on;
}

// Either of them: only for what the island does once for all its pets (a
// watch, a timer).
bool PetOn() {
    return PetOn(kPetFaisca) || PetOn(kPetToothless);
}
