/* The reactor without a screen, so that tests can run it. One step is a tenth of a second. */
#ifndef REACTOR_H
#define REACTOR_H

enum { STEPS = 10, SHIFT = 180 * STEPS, HISTORY = 48, LOG = 5 };
enum trouble { NONE, PUMP, LEAK, STUCK, FUSE, TROUBLES };
enum ending { RUNNING, MELTED, BURST, FIRED, SURVIVED };

typedef struct {
    unsigned seed;
    int time;            /* steps since the start */
    int rods;            /* 0 is out, 9 is all the way in */
    int pump;            /* 0 to 9 */
    int valve;           /* steam to the turbine, 0 to 9 */
    double heat;         /* degrees */
    double pressure;     /* bar */
    double water;        /* percent */
    double power;        /* megawatts to the city */
    double demand;       /* megawatts that the city wants */
    double anger;        /* of the city, 100 ends your career */
    double energy;       /* megawatt hours, this is the score */
    enum trouble trouble;
    int trouble_age;     /* steps since it began: after a while it gets worse */
    int next_trouble;
    int repair;          /* 0 to 100 */
    enum ending ending;
    double history[HISTORY];
    const char *log[LOG];
} Reactor;

void reactor_start(Reactor *r, unsigned seed);
void reactor_step(Reactor *r);
void reactor_repair(Reactor *r); /* each call is one push of the key */
const char *reactor_trouble(enum trouble t);
int reactor_autopilot(Reactor *r); /* sets the levers as a calm person would */

#endif
