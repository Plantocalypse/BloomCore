#include "bloomcore/animation.h"

#include <cmath>

namespace bloom {

Status AnimationController::addClip(const std::string& name, const Clip& clip) {
    if (name.empty() || clip.frames <= 0 || !std::isfinite(clip.fps) || clip.fps <= 0 ||
        clip.fps > 1000) {
        return Status::InvalidArgument;
    }
    return clips_.emplace(name, clip).second ? Status::Ok : Status::AlreadyExists;
}

Status AnimationController::addEvent(const std::string& clip, int frame, const std::string& event) {
    const auto it = clips_.find(clip);
    if (it == clips_.end()) return Status::NotFound;
    if (frame < 0 || frame >= it->second.frames) return Status::OutOfRange;
    events_.push_back({clip, frame, event});
    return Status::Ok;
}

void AnimationController::emit(std::vector<FrameEvent>* out) const {
    for (const auto& e : events_) {
        if (e.clip == current_ && e.frame == frame_) out->push_back(e);
    }
}

void AnimationController::enter(const std::string& name, std::vector<FrameEvent>* out) {
    current_ = name;
    frame_ = 0;
    finished_ = false;
    emit(out);
}

Status AnimationController::play(const std::string& name) {
    if (!clips_.count(name)) return Status::NotFound;
    time_ = 0;
    pending_.clear();
    enter(name, &pending_);  // frame 0 events are delivered by the next update()
    return Status::Ok;
}

std::vector<FrameEvent> AnimationController::update(float seconds) {
    std::vector<FrameEvent> out;
    out.swap(pending_);
    if (current_.empty() || finished_ || !std::isfinite(seconds) || seconds <= 0) return out;
    time_ += seconds > 1.0f ? 1.0f : seconds;
    while (!finished_) {
        const Clip& clip = clips_.at(current_);
        const float step = 1.0f / clip.fps;
        if (time_ + 1e-6f < step) break;
        time_ -= step;
        if (frame_ + 1 < clip.frames) {
            ++frame_;
            emit(&out);
        } else if (clip.loop) {
            frame_ = 0;
            emit(&out);
        } else if (clips_.count(clip.next)) {
            enter(clip.next, &out);
        } else {
            finished_ = true;
        }
    }
    return out;
}

}  // namespace bloom
