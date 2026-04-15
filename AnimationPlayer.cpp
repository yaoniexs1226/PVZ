#include "AnimationPlayer.h"

AnimationPlayer::AnimationPlayer()
    : frameInterval(0.2f), timer(0.0f), frameIndex(0), loop(true), finished(false), speedScale(1.0f) {
}

AnimationPlayer::AnimationPlayer(std::vector<ResID> frameList, float interval, bool shouldLoop)
    : frames(std::move(frameList)),
    frameInterval(interval),
    timer(0.0f),
    frameIndex(0),
    loop(shouldLoop),
    finished(false),
    speedScale(1.0f) {
}

void AnimationPlayer::update(float deltaTime) {
    if (frames.empty() || frameInterval <= 0.0f || speedScale <= 0.0f || finished) {
        return;
    }

    timer += deltaTime * speedScale;
    while (timer >= frameInterval) {
        timer -= frameInterval;
        if (frameIndex + 1 < frames.size()) {
            ++frameIndex;
        }
        else if (loop) {
            frameIndex = 0;
        }
        else {
            frameIndex = frames.size() - 1;
            finished = true;
            break;
        }
    }
}

ResID AnimationPlayer::currentFrame() const {
    if (frames.empty()) {
        return RES_PEASHOOTER;
    }
    return frames[frameIndex];
}

void AnimationPlayer::setClip(std::vector<ResID> frameList, float interval, bool shouldLoop, bool resetPlayback) {
    frames = std::move(frameList);
    frameInterval = interval;
    loop = shouldLoop;
    if (resetPlayback) {
        reset();
    }
    else if (frames.empty()) {
        frameIndex = 0;
        timer = 0.0f;
        finished = false;
    }
    else if (frameIndex >= frames.size()) {
        frameIndex = frames.size() - 1;
    }
}

void AnimationPlayer::reset() {
    timer = 0.0f;
    frameIndex = 0;
    finished = false;
}

void AnimationPlayer::setLoop(bool shouldLoop) {
    loop = shouldLoop;
    if (loop) {
        finished = false;
    }
}

void AnimationPlayer::setSpeed(float scale) {
    if (scale <= 0.0f) {
        speedScale = 1.0f;
        return;
    }
    speedScale = scale;
}

bool AnimationPlayer::isFinished() const {
    return finished;
}
