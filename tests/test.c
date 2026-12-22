/* Plays the game without a screen, many times. */
#include "../reactor.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failed;
#define CHECK(what, ok) do { int fine = (ok); printf("%s %s\n", fine ? "ok   " : "FAIL ", what); failed += !fine; } while (0)

static Reactor play(unsigned seed, int calm, int rods, int pump, int valve, int *sane) {
    Reactor r;
    reactor_start(&r, seed);
    if (!calm) { r.rods = rods; r.pump = pump; r.valve = valve; }
    while (r.ending == RUNNING) {
        if (calm) reactor_autopilot(&r);
        reactor_step(&r);
        if (!(isfinite(r.heat) && isfinite(r.pressure) && isfinite(r.power) && r.water >= 0 && r.water <= 100 && r.rods >= 0 && r.rods <= 9 && r.time <= SHIFT)) *sane = 0;
    }
    return r;
}

int main(void) {
    int survived = 0, alone = 0, sane = 1, seen[5] = {0};
    double least = 1e9, most = 0;
    for (unsigned seed = 1; seed <= 500; seed++) {
        Reactor r = play(seed, 1, 0, 0, 0, &sane);
        survived += r.ending == SURVIVED;
        seen[r.ending]++;
        if (r.ending == SURVIVED) { least = fmin(least, r.energy); most = fmax(most, r.energy); }
        Reactor n = play(seed, 0, 5, 5, 5, &sane);
        alone += n.ending == SURVIVED;
        seen[n.ending]++;
    }
    printf("      a calm player survives %d of 500, %.0f to %.0f MWh. Nobody at the levers: %d\n", survived, least, most, alone);
    CHECK("a calm player mostly survives", survived >= 450);
    CHECK("but not without effort: alone, the reactor mostly does not", alone <= 5);
    CHECK("rods out and no pump: meltdown", play(7, 0, 0, 0, 5, &sane).ending == MELTED);
    CHECK("steam without a way out: it bursts", play(7, 0, 3, 9, 0, &sane).ending == BURST);
    CHECK("all rods in: safe, dark, and fired", play(7, 0, 9, 5, 5, &sane).ending == FIRED);
    CHECK("the numbers stay sane", sane);

    Reactor a = play(42, 1, 0, 0, 0, &sane), b = play(42, 1, 0, 0, 0, &sane), c = play(43, 1, 0, 0, 0, &sane);
    CHECK("the same number is the same shift", a.energy == b.energy && a.time == b.time);
    CHECK("another number is another shift", a.energy != c.energy);

    Reactor r;
    reactor_start(&r, 5);
    reactor_repair(&r);
    CHECK("there is nothing to repair at the start", r.repair == 0);
    while (r.trouble == NONE) { reactor_autopilot(&r); reactor_step(&r); }
    int pushes = 0;
    while (r.trouble != NONE) { reactor_repair(&r); pushes++; }
    CHECK("a repair takes twelve pushes", pushes == 12);
    CHECK("there are words for it", strlen(reactor_trouble(FUSE)) > 5 && r.log[0]);
    double before = a.energy;
    reactor_step(&a);
    CHECK("after the end nothing moves", a.energy == before);
    if (failed) printf("%d failed\n", failed); else puts("all tests passed");
    return failed != 0;
}
