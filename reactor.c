#include "reactor.h"

#include <string.h>

/* A small generator of our own: the same seed gives the same shift on every computer. */
static unsigned chance(Reactor *r, unsigned below) {
    r->seed ^= r->seed << 13;
    r->seed ^= r->seed >> 17;
    r->seed ^= r->seed << 5;
    return r->seed % below;
}

static double clamp(double x, double low, double high) { return x < low ? low : x > high ? high : x; }

static void say(Reactor *r, const char *text) {
    memmove(r->log + 1, r->log, sizeof r->log - sizeof r->log[0]);
    r->log[0] = text;
}

const char *reactor_trouble(enum trouble t) {
    switch (t) {
    case PUMP: return "THE PUMP IS JAMMED";
    case LEAK: return "WATER IS LEAKING";
    case STUCK: return "THE RODS ARE STUCK";
    case FUSE: return "A GOBLIN HAS THE FUSE";
    default: return "";
    }
}

void reactor_start(Reactor *r, unsigned seed) {
    memset(r, 0, sizeof *r);
    r->seed = seed ? seed : 1;
    r->rods = 5;
    r->pump = 5;
    r->valve = 5;
    r->heat = 290;
    r->pressure = 70;
    r->water = 100;
    r->demand = 450;
    r->next_trouble = 20 * STEPS;
    say(r, "Your shift begins. The one before you left early.");
}

void reactor_repair(Reactor *r) {
    if (r->ending != RUNNING || r->trouble == NONE) return;
    r->repair += 9;
    if (r->repair < 100) return;
    say(r, r->trouble == FUSE ? "You traded the fuse for a sandwich." : "Repaired. With tape.");
    r->trouble = NONE;
    r->repair = 0;
    r->next_trouble = (int)(12 * STEPS + chance(r, 14 * STEPS));
}

static void begin_trouble(Reactor *r) {
    static const char *const words[] = {"", "Clonk. That was the pump.", "Why is the floor wet?", "The rods do not move any more.", "Small green feet run away."};
    r->trouble = (enum trouble)(1 + chance(r, TROUBLES - 1));
    r->repair = 0;
    r->trouble_age = 0;
    say(r, words[r->trouble]);
}

void reactor_step(Reactor *r) {
    if (r->ending != RUNNING) return;
    r->time++;

    if (r->trouble == NONE && --r->next_trouble <= 0) begin_trouble(r);
    if (r->trouble != NONE && ++r->trouble_age == 12 * STEPS) say(r, "It is getting worse. Do something!");
    if (r->time % (15 * STEPS) == 0) {
        double before = r->demand;
        r->demand = 250 + 50 * chance(r, 12);
        if (r->demand > before + 150) say(r, "Everybody makes tea. The city wants more.");
        if (r->demand < before - 150) say(r, "The city goes to bed. It wants less.");
    }

    double pump = r->trouble == PUMP ? r->pump * 0.25 : r->pump;
    double valve = r->trouble == FUSE && r->valve > 1 ? 1 : r->valve;
    double worse = r->trouble != NONE && r->trouble_age > 12 * STEPS ? (r->trouble_age - 12 * STEPS) * 0.35 : 0;

    /* The fuel: hot fuel is a little less lively, which is what keeps real ones calm, too */
    double fission = (10 - r->rods) * 24.0 * clamp(1.15 - (r->heat - 290) / 1400, 0.4, 1.3) + 12 + worse;
    double cooling = (pump * 17 + 8) * clamp((r->heat - 90) / 200, 0, 4) * (0.3 + 0.7 * r->water / 100);
    r->heat = clamp(r->heat + (fission - cooling) * 0.035, 40, 2000);

    /* Steam comes from what the water takes away, and leaves through the turbine */
    double steam = cooling * clamp((r->heat - 180) / 110, 0, 2.2);
    double out = valve * 0.44 * r->pressure;
    r->pressure = clamp(r->pressure + (steam - out) * 0.012, 1, 400);
    r->power += (out * 3.05 - r->power) * 0.08;

    r->water = clamp(r->water + (r->trouble == LEAK ? -0.45 : 0.3) - (r->heat > 520 ? 0.25 : 0), 0, 100);

    double wrong = r->power < r->demand ? r->demand - r->power : (r->power - r->demand) * 0.35;
    r->anger = clamp(r->anger + (wrong > 90 ? (wrong - 90) * 0.0016 : -0.12), 0, 100);
    r->energy += (r->power < r->demand ? r->power : r->demand) / (3600.0 * STEPS);

    if (r->time % (2 * STEPS) == 0) {
        memmove(r->history, r->history + 1, sizeof r->history - sizeof r->history[0]);
        r->history[HISTORY - 1] = r->heat;
    }
    if (r->heat >= 900) { r->ending = MELTED; say(r, "It is very bright in here."); }
    else if (r->pressure >= 170) { r->ending = BURST; say(r, "The lid is gone. It may come back."); }
    else if (r->anger >= 100) { r->ending = FIRED; say(r, "The mayor wants to talk to you."); }
    else if (r->time >= SHIFT) { r->ending = SURVIVED; say(r, "The next shift is here. Nobody asks about the tape."); }
}

static int nearest(double x) { return (int)(x + 100.5) - 100; }

static int toward(int now, int wanted, int least) {
    if (wanted > 9) wanted = 9;
    if (wanted < least) wanted = least;
    return now + (wanted > now) - (wanted < now);
}

int reactor_autopilot(Reactor *r) {
    if (r->trouble != NONE && r->time % 2 == 0) reactor_repair(r);
    if (r->time % 5) return 0;
    /* Works out how much heat the city needs, and moves each lever one step in that direction */
    double wanted = r->demand / 4.15;
    int rods = nearest(10 - (wanted - 12) / 27) + (r->heat > 380) + 2 * (r->heat > 450) + (r->pressure > 120);
    int pump = r->heat > 370 ? 9 : nearest((wanted / 1.2 - 8) / 17);
    int valve = r->pressure > 115 ? 9 : nearest(r->demand / (1.342 * (r->pressure > 20 ? r->pressure : 20)));
    if (r->trouble != STUCK) r->rods = toward(r->rods, rods, 0);
    r->pump = toward(r->pump, pump, 1);
    r->valve = toward(r->valve, valve, 1);
    return 1;
}
