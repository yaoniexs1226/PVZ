#pragma once

#include <vector>
#include "ResManager.h"

class AnimationPlayer {
private:
    std::vector<ResID> frames;
    float frameInterval;
    float timer;
    size_t frameIndex;
    bool loop;
    bool finished;
    float speedScale;
public:
    AnimationPlayer();
    AnimationPlayer(std::vector<ResID> frameList, float interval, bool shouldLoop = true);

    void update(float deltaTime);
    ResID currentFrame() const;
    void setClip(std::vector<ResID> frameList, float interval, bool shouldLoop = true, bool resetPlayback = true);
    void reset();
    void setLoop(bool shouldLoop);
    void setSpeed(float scale);
    bool isFinished() const;
};
