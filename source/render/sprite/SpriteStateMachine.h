//
// Created by Alienso on 8.8.2024.
//

#ifndef RHYTHM_SPRITESTATEMACHINE_H
#define RHYTHM_SPRITESTATEMACHINE_H

#include <vector>

struct AnimationClip {
    unsigned int row = 0;        //Texture table row
    unsigned int frameCount = 1;
    float duration = 0.7f;       //Of the whole clip, in seconds. In beats if beatSynced
    bool loop = true;            //Clips that don't loop stay on their last frame
    bool beatSynced = false;     //Looping clips also follow the song, so frame 0 always lands on the beat
    unsigned int priority = 0;   //Until a non-looping clip finishes, changeState can't replace it with a lower priority one
    unsigned int firstFrame = 0; //Texture table column where the clip starts
};

//TODO make a new class SpriteSheet so fields related to that are moved there. Only the animation logic should remain here.
class SpriteStateMachine {

public:
    SpriteStateMachine();
    SpriteStateMachine(unsigned int stateCount, unsigned int textureWidth);

    void changeState(unsigned int state);
    void restart(unsigned int state, float durationSeconds = 0); //Always plays from the start. Duration overrides the one from the clip
    void setTimeLeft(float seconds); //Speeds up or slows down the rest of a non-looping clip, without skipping frames
    [[nodiscard]] float getTimeLeft() const;
    [[nodiscard]] unsigned int getState() const;
    [[nodiscard]] unsigned int getRow() const; //Texture table row
    [[nodiscard]] unsigned int getStateCount() const;
    [[nodiscard]] unsigned int getAnimationFrame() const; //Texture Table column
    [[nodiscard]] unsigned int getTextureWidth() const;
    [[nodiscard]] bool isFinished() const; //Never true for looping clips
    [[nodiscard]] float getDuration(unsigned int state) const; //In seconds

    void setClips(std::vector<AnimationClip> clips); //One for each state
    void setTexturesCount(const std::vector<unsigned int>& textureCount); //Shorthand for looping clips where state == row
    void setDuration(float seconds); //For all clips
    void setReversed(bool reversed);

private:
    unsigned int state = 0;
    unsigned int stateCount = 1;
    //TODO some of this fields don't need to be in each instance of the class
    std::vector<AnimationClip> clips;
    unsigned int textureWidth = 1;
    float startTime;
    float currentDuration = 0.7f;
    bool reversed = false;
};


#endif //RHYTHM_SPRITESTATEMACHINE_H
