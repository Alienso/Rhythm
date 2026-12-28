//
// Created by Alienso on 8.8.2024.
//

#include "SpriteStateMachine.h"
#include "reference/GameClock.h"
#include "manager/BeatManager.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <utility>

SpriteStateMachine::SpriteStateMachine() : clips(1), startTime(GameClock::now()) {

}

SpriteStateMachine::SpriteStateMachine(unsigned int stateCount, unsigned int textureWidth) : stateCount(stateCount), clips(1), textureWidth(textureWidth), startTime(GameClock::now()) {

}

void SpriteStateMachine::changeState(unsigned int newState) {
    assert(newState < clips.size());
    if (newState == state)
        return;
    const AnimationClip& current = clips[state];
    if (!current.loop && !isFinished() && clips[newState].priority < current.priority)
        return;
    restart(newState);
}

void SpriteStateMachine::restart(unsigned int newState, float durationSeconds) {
    assert(newState < clips.size());
    state = newState;
    startTime = GameClock::now();
    currentDuration = durationSeconds > 0 ? durationSeconds : getDuration(newState);
    reversed = false;
}

void SpriteStateMachine::setTimeLeft(float seconds) {
    float progress = (GameClock::now() - startTime) / currentDuration;
    if (progress >= 1.0f)
        return;
    currentDuration = seconds / (1.0f - progress);
    startTime = GameClock::now() - progress * currentDuration;
}

float SpriteStateMachine::getTimeLeft() const {
    return std::max(startTime + currentDuration - GameClock::now(), 0.0f);
}

unsigned int SpriteStateMachine::getState() const {
    return state;
}

unsigned int SpriteStateMachine::getRow() const {
    return clips[state].row;
}

unsigned int SpriteStateMachine::getStateCount() const {
    return stateCount;
}

unsigned int SpriteStateMachine::getAnimationFrame() const {
    const AnimationClip& clip = clips[state];

    float progress;
    if (clip.loop && clip.beatSynced)
        progress = BeatManager::getCurrentBeat() / clip.duration;
    else
        progress = (GameClock::now() - startTime) / currentDuration;

    if (clip.loop)
        progress -= std::floor(progress);

    unsigned int frame = std::min((unsigned int)(std::max(progress, 0.0f) * (float)clip.frameCount), clip.frameCount - 1);
    return clip.firstFrame + (reversed ? clip.frameCount - 1 - frame : frame);
}

unsigned int SpriteStateMachine::getTextureWidth() const {
    return textureWidth;
}

bool SpriteStateMachine::isFinished() const {
    return !clips[state].loop && GameClock::now() - startTime >= currentDuration;
}

float SpriteStateMachine::getDuration(unsigned int state) const {
    const AnimationClip& clip = clips[state];
    return clip.beatSynced ? clip.duration * BeatManager::getSecondsPerBeat() : clip.duration;
}

void SpriteStateMachine::setClips(std::vector<AnimationClip> newClips) {
    assert(!newClips.empty());
    clips = std::move(newClips);
    restart(0);
}

void SpriteStateMachine::setTexturesCount(const std::vector<unsigned int>& textureCount) {
    std::vector<AnimationClip> newClips;
    for (unsigned int i = 0; i < textureCount.size(); i++)
        newClips.push_back({i, textureCount[i]});
    setClips(std::move(newClips));
}

void SpriteStateMachine::setDuration(float seconds) {
    for (AnimationClip& clip : clips)
        clip.duration = seconds;
    currentDuration = getDuration(state);
}

void SpriteStateMachine::setReversed(bool reversed) {
    this->reversed = reversed;
}
