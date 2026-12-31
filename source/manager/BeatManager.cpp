//
// Created by Vladimir Arsenijevic on 6.5.2026.
//

#include <cassert>
#include <cmath>
#include <GLFW/glfw3.h>
#include "BeatManager.h"

void BeatManager::buildBeatFrames(SoundInstance *soundInstance_) {
    soundInstance = soundInstance_;
    currentFrameIndex = 0;
    songTime = soundInstance_->getCurrentRuntime();

    long soundFramesPerSecond = soundInstance_->getSampleRate() * soundInstance_->getNumberOfChannels();
    int soundFramesPerBeat = soundFramesPerSecond * 60 / soundInstance_->getBpm();
    int totalBeatFrames = (soundInstance_->getDataSize() - soundInstance_->getFirstBeatOffset()) / soundFramesPerBeat; //approximation

    beatFrames.clear();
    beatFrames.reserve(totalBeatFrames);

    long currentSoundFrame = (long)soundInstance_->getFirstBeatOffset() - soundFramesPerBeat / 2; //Offset this by half of beat frame

    while (true){
        float begin = currentSoundFrame * 1.0f / soundFramesPerSecond;
        currentSoundFrame += soundFramesPerBeat;
        float end = currentSoundFrame * 1.0f / soundFramesPerSecond;
        beatFrames.emplace_back(begin, end);

        if (currentSoundFrame >= (long)soundInstance_->getDataSize())
            break;
    }
}

void BeatManager::onUpdate(float deltaTime) {
    constexpr float maxDifference = 0.1f; //Larger ones are from seeking
    constexpr float correctionSpeed = 1.0f;

    //Position of the sound moves in jumps, each time audio device asks for more data. Measure the time ourselves and only follow it slowly
    songTime += deltaTime;
    float difference = soundInstance->getCurrentRuntime() - songTime;
    if (std::abs(difference) > maxDifference)
        songTime += difference;
    else
        songTime += difference * (1.0f - std::exp(-correctionSpeed * deltaTime));

    if (songTime > beatFrames[currentFrameIndex].end) {
        if ((size_t)currentFrameIndex < beatFrames.size() - 1){
            currentFrameIndex++;
        }
    }
}

BeatTimeFrame &BeatManager::getCurrentFrame() {
    return beatFrames[currentFrameIndex];
}

float BeatManager::getCurrentOffset() {
    return std::abs(getCurrentFrame().middle - songTime);
}

float BeatManager::getSecondsPerBeat() {
    if (beatFrames.empty())
        return 0.5f;
    return getCurrentFrame().end - getCurrentFrame().begin;
}

float BeatManager::getCurrentBeat() {
    if (beatFrames.empty())
        return 0.0f;
    return (float)currentFrameIndex + (songTime - getCurrentFrame().middle) / getSecondsPerBeat();
}

float BeatManager::getTimeToBeat(int count) {
    float beats = getCurrentBeat();
    return (std::floor(beats) + (float)count - beats) * getSecondsPerBeat();
}
