#include "bloomcore/actions.h"

#include <cmath>

namespace bloom {

Result<int> runSummon(const SummonParams& p, const ActorPosition& from, GameBridge& game) {
    if (p.zombieType.empty() || p.count < 1 || p.count > 16 || !std::isfinite(p.gridXOffset)) {
        return {Status::InvalidArgument, 0};
    }
    const long long lane = static_cast<long long>(from.lane) + p.laneOffset;
    if (lane < 0 || lane >= game.laneCount()) return {Status::OutOfRange, 0};
    int spawned = 0;
    for (int i = 0; i < p.count; ++i) {
        if (!game.spawnZombie(p.zombieType, static_cast<int>(lane), from.gridX + p.gridXOffset)) {
            return {Status::NotFound, spawned};
        }
        ++spawned;
    }
    return {Status::Ok, spawned};
}

Status runProjectile(const ProjectileParams& p, int frame, const std::string& label,
                     const ActorPosition& from, GameBridge& game) {
    if (p.projectileType.empty() || (p.triggerFrame < 0 && p.triggerLabel.empty()) ||
        !std::isfinite(p.damageOverride)) {
        return Status::InvalidArgument;
    }
    const bool hit = p.triggerLabel.empty() ? frame == p.triggerFrame : label == p.triggerLabel;
    if (!hit) return Status::NotFound;
    return game.fireProjectile(p.projectileType, from, p.damageOverride) ? Status::Ok
                                                                          : Status::Unsupported;
}

}  // namespace bloom
