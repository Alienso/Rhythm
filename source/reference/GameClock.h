#ifndef RHYTHM_GAMECLOCK_H
#define RHYTHM_GAMECLOCK_H

/**
 * Time as the game world sees it. Animations use this instead of the real clock, so they stop together with everything else.
 * Music is not affected.
 */
class GameClock {

public:
    [[nodiscard]] static float now() { return time; }

    // Takes real time that has passed and returns how much of it the game should simulate
    static float tick(float realDeltaTime) {
        if (freezeTime > 0) {
            freezeTime -= realDeltaTime;
            return 0.0f;
        }
        time += realDeltaTime;
        return realDeltaTime;
    }

    // Hit-stop
    static void freeze(float seconds) {
        if (seconds > freezeTime)
            freezeTime = seconds;
    }

private:
    static inline float time = 0;
    static inline float freezeTime = 0;
};

#endif //RHYTHM_GAMECLOCK_H
