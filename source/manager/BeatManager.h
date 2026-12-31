//
// Created by Vladimir Arsenijevic on 6.5.2026.
//

#ifndef RHYTHM_BEATMANAGER_H
#define RHYTHM_BEATMANAGER_H

#include <vector>
#include "sound/Sound.h"

/**
 * Create time frames for beats, but don't make boundaries from beat to beat, but instead use middles between the two beats.
 * This way, the middle of the timeframe is the beat itself, so calculating how offbeat something is, is how off the middle the button is pressed.
 * Current beat is always the timeframe currently selected
 */

class BeatTimeFrame {
public:
    BeatTimeFrame(float begin_, float end_) : begin(begin_), end(end_){
        middle = (end_ + begin_) / 2.0f;
    }
    float begin;
    float middle;
    float end;
};

class BeatManager {
public:
    static void buildBeatFrames(SoundInstance* soundInstance);
    static void onUpdate(float deltaTime);
    static BeatTimeFrame& getCurrentFrame();
    static float getCurrentOffset();
    static float getCurrentBeat(); //Position in the song measured in beats. Whole numbers are exactly on the beat
    static float getSecondsPerBeat();
    static float getTimeToBeat(int beatCount); //Seconds until the count-th upcoming beat

private:
    BeatManager() = default;

    static inline SoundInstance* soundInstance = nullptr;
    static inline int currentFrameIndex = 0;
    static inline float songTime = 0.0f; //In seconds
    static inline std::vector<BeatTimeFrame> beatFrames = {};

};


#endif //RHYTHM_BEATMANAGER_H
