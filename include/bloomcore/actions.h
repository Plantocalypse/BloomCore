#pragma once
#include <string>
#include "bloomcore/export.h"
#include "bloomcore/result.h"

namespace bloom {

struct SummonParams {
    std::string zombieType;    // "ZombieType"
    int count = 1;             // "Count", 1..16
    int laneOffset = 0;        // "LaneOffset"
    float gridXOffset = 0.0f;  // "GridXOffset"
};

struct ProjectileParams {
    std::string projectileType;   // "ProjectileType"
    int triggerFrame = -1;        // "TriggerFrame" as a number, or
    std::string triggerLabel;     // "TriggerFrame" as a label
    float damageOverride = -1.0f;  // "DamageOverride", negative = keep default
};

struct ActorPosition {
    int lane = 0;      // 0 based
    float gridX = 0;
};

// What the game has to provide. There is NO implementation in BloomCore:
// each method needs functions found by reverse engineering your libPVZ2.so.
class GameBridge {
public:
    virtual ~GameBridge() = default;
    virtual int laneCount() const = 0;
    virtual bool spawnZombie(const std::string& type, int lane, float gridX) = 0;
    virtual bool fireProjectile(const std::string& type, const ActorPosition& from,
                                float damageOverride) = 0;
};

// value = number of zombies actually spawned.
BLOOM_API Result<int> runSummon(const SummonParams& p, const ActorPosition& from, GameBridge& game);
// Call when the animation reaches a frame. NotFound = not the trigger frame.
BLOOM_API Status runProjectile(const ProjectileParams& p, int frame, const std::string& label,
                               const ActorPosition& from, GameBridge& game);

}  // namespace bloom
