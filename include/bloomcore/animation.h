#pragma once
#include <map>
#include <string>
#include <vector>

#include "bloomcore/export.h"
#include "bloomcore/result.h"

namespace bloom {

struct Clip {
    int frames = 0;
    float fps = 60.0f;
    bool loop = false;
    std::string next;  // clip to play after a non-looping clip ends
};

struct FrameEvent {
    std::string clip;
    int frame = 0;
    std::string name;
};

// Timing and state only. Drawing the frame is the game's (or your) job.
class BLOOM_API AnimationController {
public:
    Status addClip(const std::string& name, const Clip& clip);
    Status addEvent(const std::string& clip, int frame, const std::string& event);
    Status play(const std::string& name);
    // Advances time and returns events crossed, in order. Max step is 1 second.
    std::vector<FrameEvent> update(float seconds);
    int frame() const { return frame_; }
    const std::string& current() const { return current_; }
    bool finished() const { return finished_; }

private:
    void enter(const std::string& name, std::vector<FrameEvent>* out);
    void emit(std::vector<FrameEvent>* out) const;
    std::map<std::string, Clip> clips_;
    std::vector<FrameEvent> events_;
    std::vector<FrameEvent> pending_;
    std::string current_;
    int frame_ = 0;
    float time_ = 0;
    bool finished_ = false;
};

}  // namespace bloom
