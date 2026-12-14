#pragma once
#include "dialogue.hpp"

namespace Dialogues {

// clang-format off

inline constexpr DialogueLine ENGINEER_FIRST_TALK[] = {
    {"YOU",      "Excuse me, I want to cross the street"},
    {"ENGINEER", "Sorry, we're repainting the street"},
    {"ENGINEER", "I can't let you through"},
    {"YOU",      "But I need to get to 370 Jay Street!"},
    {"ENGINEER", "Hmm... I don't know, the paint we use is quite toxic"},
    {"ENGINEER", "We make it out of nuclear waste, it's cheaper and lasts longer"},
    {"YOU",      "Oh, is that why it smells so bad?"},
    {"ENGINEER", "Tell you what, we're doing some construction up there"},
    {"ENGINEER", "Behind me is a ladder up to the scaffolding"},
    {"ENGINEER", "You can climb it and get to the building"},
    {"ENGINEER", "See that open window up there? I bet you can get to it and crawl in"},
    {"YOU",      "Thanks!"},
};

inline constexpr DialogueLine ENGINEER_REPEAT_TALK[] = {
    {"ENGINEER", "Watch your step up there"},
};

inline constexpr DialogueLine SCAFFOLDING_LOCKED[] = {
    {"ENGINEER", "Oi! What do you think you're doing?"},
};

inline constexpr DialogueLine SCAFFOLDING_FALL[] = {
    {"ENGINEER", "Whoa! Quite a bad fall you just had"},
    {"ENGINEER", "You should be more careful"},
    {"ENGINEER", "We're already on our last straw with OSHA... It's a long story"},
};

inline constexpr DialogueLine CROWBAR_FIRST_ENCOUNTER[] = {
    {"WORKER", "Hey! You're not supposed to be up here!"},
    {"WORKER", "Who even are you?"},
    {"WORKER", "A professor?? Pssh, like I'll believe that!"},
    {"WORKER", "Wait a minute..."},
    {"WORKER", "You must be the OSHA inspector!"},
    {"WORKER", "Heh, you guys clearly didn't learn your lesson from last time"},
    {"WORKER", "Boys, get him!!"},
};

inline constexpr DialogueLine BOSS_1_INTRO[] = {
    {"STERLING", "who goes there?"},
};

inline constexpr DialogueLine BOSS_1_DEFEAT[] = {
    {"swordsman", "gg"},
    {"you", "ggez"},
    {"swordsman", "oh yeah?"},
    {"swordsman", "say that again i dare you"},
    {"you", "i said ggez"},
    {"swordsman", "i'll make you regret that..."},
    {"swordsman", "Domain Expansion: Flight of the Jabberwocky"},
};

// clang-format on

}  // namespace Dialogues
