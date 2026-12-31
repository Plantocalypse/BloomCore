#include <cstdio>
#include <fstream>

#include <sys/wait.h>
#include <unistd.h>

#include <csignal>
#include <sstream>

#include "bloomcore/actions.h"
#include "bloomcore/animation.h"
#include "bloomcore/api.h"
#include "bloomcore/compat.h"
#include "bloomcore/crash.h"
#include "bloomcore/extension.h"
#include "bloomcore/factory.h"
#include "bloomcore/module.h"
#include "bloomcore/resources.h"

using namespace bloom;

static int failures = 0;
#define CHECK(x)                                              \
    do {                                                      \
        if (!(x)) {                                           \
            std::printf("FAIL line %d: %s\n", __LINE__, #x);  \
            ++failures;                                       \
        }                                                     \
    } while (0)

struct Seed : Object {
    const char* typeName() const override { return "Seed"; }
};

struct FakeGame : GameBridge {
    int spawned = 0, fired = 0;
    int laneCount() const override { return 5; }
    bool spawnZombie(const std::string&, int, float) override { return ++spawned > 0; }
    bool fireProjectile(const std::string&, const ActorPosition&, float) override {
        return ++fired > 0;
    }
};

int main() {
    const auto self = findModule("libBloomCore.so");
    CHECK(self.ok());
    CHECK(!findModule("libnope.so").ok());
    CHECK(bloom_probe("libBloomCore.so") == 0);
    CHECK(bloom_probe(nullptr) == -1);
    const auto symbol = findSymbol(self.value, "bloom_version");
    CHECK(symbol.ok());
    const auto offset = reinterpret_cast<std::uintptr_t>(symbol.value) - self.value.base;
    CHECK(codeAddress(self.value, offset).ok());
    CHECK(codeAddress(self.value, ~std::uintptr_t{0} / 2).status == Status::OutOfRange);

    CompatDatabase db;
    CHECK(db.loadText("# t\nbuild abc\nfoo 0x10\n") == Status::Ok);
    CHECK(db.offset("abc", "foo").value == 16);
    CHECK(db.offset("zzz", "foo").status == Status::Unsupported);
    CHECK(db.offset("abc", "bar").status == Status::NotFound);
    CHECK(db.loadText("build abc\nfoo -1\n") == Status::InvalidArgument);
    CHECK(db.loadText("foo 1\n") == Status::InvalidArgument);
    CHECK(db.offset("abc", "foo").value == 16);

    Factory factory;
    CHECK(factory.add("Seed", [] { return std::make_unique<Seed>(); }) == Status::Ok);
    CHECK(factory.add("Seed", [] { return std::make_unique<Seed>(); }) == Status::AlreadyExists);
    CHECK(factory.create("Seed").ok());
    CHECK(factory.create("Nut").status == Status::NotFound);

    ExtensionStore store;
    int object = 0;
    CHECK(store.set(&object, "hp", 5) == Status::Ok);
    CHECK(store.get(&object, "hp").value == 5);
    store.release(&object);
    CHECK(!store.get(&object, "hp").ok());

    AnimationController anim;
    CHECK(anim.addClip("attack", {3, 60, false, "idle"}) == Status::Ok);
    CHECK(anim.addClip("idle", {2, 60, true, ""}) == Status::Ok);
    CHECK(anim.addEvent("attack", 2, "hit") == Status::Ok);
    CHECK(anim.addEvent("attack", 3, "x") == Status::OutOfRange);
    CHECK(anim.play("attack") == Status::Ok);
    const auto events = anim.update(2.0f / 60);
    CHECK(events.size() == 1 && events[0].name == "hit" && anim.frame() == 2);
    anim.update(1.0f / 60);
    CHECK(anim.current() == "idle" && anim.frame() == 0);

    ResourceRegistry resources;
    std::ofstream("bloom_tmp.txt") << "x";
    CHECK(resources.add("a", "bloom_tmp.txt") == Status::Ok);
    CHECK(resources.add("b", "missing.file") == Status::IoError);
    CHECK(resources.find("a").ok());
    std::remove("bloom_tmp.txt");
    const auto obb = parseObbName("main.123.com.example.game.obb");
    CHECK(obb.ok() && obb.value.versionCode == 123 && obb.value.package == "com.example.game");
    CHECK(!parseObbName("main.x.a.obb").ok());
    CHECK(!parseObbName("main.1.obb").ok());

    FakeGame game;
    CHECK(runSummon({"mummy", 3, 1, 1.0f}, {2, 5}, game).value == 3);
    CHECK(runSummon({"mummy", 1, 9, 0}, {2, 5}, game).status == Status::OutOfRange);
    CHECK(runSummon({"", 1, 0, 0}, {2, 5}, game).status == Status::InvalidArgument);
    CHECK(runProjectile({"bone", 12, "", -1}, 11, "", {2, 5}, game) == Status::NotFound);
    CHECK(runProjectile({"bone", 12, "", -1}, 12, "", {2, 5}, game) == Status::Ok);
    CHECK(runProjectile({"bone", -1, "fire", 40}, 3, "fire", {2, 5}, game) == Status::Ok);
    CHECK(game.fired == 2);

    std::remove("crash_tmp.txt");
    const pid_t child = fork();
    if (child == 0) {
        installCrashLogger("crash_tmp.txt");
        noteAsset("PARTICLE_TEST");
        std::raise(SIGSEGV);
        _exit(0);
    }
    int state = 0;
    waitpid(child, &state, 0);
    CHECK(WIFSIGNALED(state) && WTERMSIG(state) == SIGSEGV);
    std::stringstream report;
    report << std::ifstream("crash_tmp.txt").rdbuf();
    CHECK(report.str().find("lastAsset=PARTICLE_TEST") != std::string::npos);
    std::remove("crash_tmp.txt");

    std::printf(failures ? "%d failure(s)\n" : "ALL TESTS PASSED\n", failures);
    return failures ? 1 : 0;
}
