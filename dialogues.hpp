#pragma once
#include "dialogue.hpp"

namespace Dialogues {

// clang-format off

inline constexpr DialogueLine CLASSROOM_INTRO[] = {
    {"YOU", "Hi my name is Sebastian Romero Cruz and I'm a CS professor at Tandon"},
    {"YOU", "I can't believe Sterling is letting me teach OOP next semester!"},
    {"YOU", "I'm so happy I could jump!"},
    {"",    "(Press [Z] to jump)"},
};

inline constexpr DialogueLine CLASSROOM_TUT_ROLL[] = {
    {"YOU", "I'm so happy I could do some somersaults!"},
    {"",    "(Press [C] to roll)"},
};

inline constexpr DialogueLine CLASSROOM_TUT_END[] = {
    {"YOU", "Oh no, look at the time! I'm late for a meeting with Sterling!"},
    {"YOU", "I promised him I'd be at his office on the 8th floor of 370 Jay Street!"},
    {"YOU", "I'd better get going!"},
};

inline constexpr DialogueLine HALLWAY_DOOR_BLOCKED[] = {
    {"YOU", "(That student is blocking the door to the stairs...)"},
    {"",    "(Press [X] to ask them nicely to move)"},
};

inline constexpr DialogueLine ELEVATOR[] = {
    {"YOU", "(This is just the second floor, I shouldn't take the elevator...)"},
};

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
    {"STERLING", "Good evening. It's nice to see you."},
    {"STERLING", "You seem excited to teach 2124 next semester."},
    {"STERLING", "But I can't let you do that."},
    {"STERLING", "I'm afraid it's time for you to go."},
    {"STERLING", "Sorry. It's not personal."},
};

inline constexpr DialogueLine BOSS_1_DEFEAT[] = {
    {"YOU",      "It's over."},
    {"YOU",      "I don't want to fight you."},
    {"YOU",      "Drop your weapon."},
    {"STERLING", "Hah! You can't get rid of me that easily."},
    {"STERLING", "I've had tenure for the past twenty years."},
    {"STERLING", "But as for you..."},
    {"STERLING", "Know the difference in power."},
    {"STERLING", "Domain Expansion: Nobles & Warriors"},
};

// clang-format on

}  // namespace Dialogues
