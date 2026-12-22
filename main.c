/* The screen and the keys. The game itself is in reactor.c */
#include "reactor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
static DWORD old_out, old_in;
static UINT old_page;
static void screen_open(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    GetConsoleMode(h, &old_out);
    SetConsoleMode(h, old_out | 0x0004); /* colors */
    GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &old_in);
    old_page = GetConsoleOutputCP();
    SetConsoleOutputCP(65001);
}
static void screen_close(void) {
    SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), old_out);
    SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), old_in);
    SetConsoleOutputCP(old_page);
}
static int is_terminal(void) { DWORD m; return GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &m) && GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &m); }
static int key(void) {
    if (!_kbhit()) return 0;
    int c = _getch();
    if (c == 0 || c == 224) { _getch(); return 0; }
    return c;
}
static void nap(int ms) { Sleep((DWORD)ms); }
#else
#include <signal.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
static struct termios old;
static void screen_open(void) {
    tcgetattr(0, &old);
    struct termios t = old;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO | ISIG);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    tcsetattr(0, TCSANOW, &t);
}
static void screen_close(void) { tcsetattr(0, TCSANOW, &old); }
static int is_terminal(void) { return isatty(0) && isatty(1); }
static int key(void) {
    unsigned char c;
    if (read(0, &c, 1) != 1) return 0;
    if (c == 27) { /* an arrow key is several characters, take them all */
        unsigned char rest[8];
        if (read(0, rest, sizeof rest) > 0) return 0;
    }
    return c;
}
static void nap(int ms) { struct timeval t = {0, ms * 1000}; select(0, NULL, NULL, NULL, &t); }
#endif

#define GREEN "\033[92m"
#define DIM "\033[32m"
#define YELLOW "\033[93m"
#define RED "\033[91m"
#define PLAIN "\033[0m"
#define END "\033[K\n"

static const char *color(double value, double warn, double bad) { return value >= bad ? RED : value >= warn ? YELLOW : GREEN; }

static void gauge(const char *name, double value, double top, double warn, double bad, const char *unit) {
    int full = (int)(value / top * 30 + 0.5);
    printf("  %-9s%s", name, color(value, warn, bad));
    for (int i = 0; i < 30; i++) fputs(i < full ? "█" : i == (int)(bad / top * 30) ? "|" : "·", stdout);
    printf(" %4.0f %s" PLAIN END, value, unit);
}

static void lever(const char *name, const char *down, const char *up, int value, int blocked) {
    printf("  %-9s" DIM "%s " PLAIN, name, down);
    for (int i = 0; i <= 9; i++) printf(i == value ? (blocked ? RED "[%d]" PLAIN : YELLOW "[%d]" PLAIN) : DIM " %d " PLAIN, i);
    printf(DIM " %s" PLAIN END, up);
}

static void chart(const Reactor *r) {
    static const char *const bars[] = {" ", "▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};
    fputs("  heat     ", stdout);
    for (int i = 0; i < HISTORY; i++) {
        int n = (int)(r->history[i] / 900 * 8 + 0.5);
        printf("%s%s", color(r->history[i], 450, 650), bars[n > 8 ? 8 : n]);
    }
    fputs(PLAIN END, stdout);
}

static void draw(const Reactor *r) {
    int left = (SHIFT - r->time) / STEPS;
    fputs("\033[H", stdout);
    printf(GREEN "  M E L T D O W N" PLAIN "      %d:%02d left in your shift      %.1f MWh" END END, left / 60, left % 60, r->energy);
    gauge("Heat", r->heat, 900, 450, 650, "°C");
    gauge("Pressure", r->pressure, 170, 105, 140, "bar");
    printf("  %-9s%s%.0f %%" PLAIN "     City %s%3.0f of %3.0f MW" PLAIN "     Mayor %s" PLAIN END, "Water",
           r->water < 40 ? RED : r->water < 75 ? YELLOW : GREEN, r->water,
           r->power < r->demand - 90 ? RED : r->power > r->demand + 250 ? YELLOW : GREEN, r->power, r->demand,
           r->anger > 70 ? RED "furious" : r->anger > 35 ? YELLOW "angry" : r->anger > 8 ? YELLOW "grumpy" : GREEN "happy");
    chart(r);
    fputs(END, stdout);
    lever("Rods", "a", "q  in: less heat", r->rods, r->trouble == STUCK);
    lever("Pump", "s", "w  cools the core", r->pump, r->trouble == PUMP);
    lever("Turbine", "d", "e  steam to power", r->valve, r->trouble == FUSE);
    fputs(END, stdout);
    if (r->trouble != NONE && r->ending == RUNNING) {
        printf("  %s!! %s" PLAIN "   hit SPACE  ", r->time / 3 % 2 ? RED : YELLOW, reactor_trouble(r->trouble));
        for (int i = 0; i < 100; i += 10) fputs(i < r->repair ? YELLOW "#" PLAIN : "-", stdout);
        fputs(END, stdout);
    } else fputs(END, stdout);
    fputs(END, stdout);
    for (int i = 0; i < LOG; i++) printf("  %s%s" PLAIN END, i ? DIM : GREEN, r->log[i] ? r->log[i] : "");
    printf(END DIM "  p: pause   x: leave" PLAIN "\033[J");
    fflush(stdout);
}

static void help(void) {
    puts("MELTDOWN: three minutes alone with a reactor, in the terminal.\n\n"
         "  meltdown           play\n"
         "  meltdown --seed N  the same shift again, to compare with friends\n"
         "  meltdown --demo    watch somebody calm do it\n\n"
         "Keep the heat below 900 degrees and the pressure below 170 bar, and give the city its power.\n"
         "  q a   control rods in and out: more in, less heat\n"
         "  w s   pump: cools the core and makes steam\n"
         "  e d   turbine: takes the steam and makes power\n"
         "  SPACE repairs what breaks");
}

int main(int argc, char **argv) {
    unsigned seed = (unsigned)time(NULL) % 100000 + 1;
    int demo = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--demo")) demo = 1;
        else if (!strcmp(argv[i], "--version")) { puts("meltdown 0.1.0"); return 0; }
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            char *end;
            unsigned long n = strtoul(argv[++i], &end, 10);
            if (*end || n == 0 || n > 4000000000UL) { fputs("meltdown: --seed needs a number\n", stderr); return 2; }
            seed = (unsigned)n;
        } else { help(); return strcmp(argv[i], "--help") && strcmp(argv[i], "-h") ? 2 : 0; }
    }
    if (!is_terminal()) { fputs("meltdown: this is a game, it needs a terminal\n", stderr); return 2; }

    Reactor r;
    reactor_start(&r, seed);
    screen_open();
    fputs("\033[?1049h\033[?25l\033[2J", stdout);
    int paused = 0, leave = 0;
    while (r.ending == RUNNING && !leave) {
        for (int k; (k = key());) {
            int rods = r.rods;
            switch (k) {
            case 'q': case 'Q': rods++; break;
            case 'a': case 'A': rods--; break;
            case 'w': case 'W': if (r.pump < 9) r.pump++; break;
            case 's': case 'S': if (r.pump > 0) r.pump--; break;
            case 'e': case 'E': if (r.valve < 9) r.valve++; break;
            case 'd': case 'D': if (r.valve > 0) r.valve--; break;
            case ' ': if (!paused) reactor_repair(&r); break;
            case 'p': case 'P': paused = !paused; break;
            case 'x': case 'X': case 3: leave = 1; break;
            default: break;
            }
            if (r.trouble != STUCK && !paused && rods >= 0 && rods <= 9) r.rods = rods;
        }
        if (!paused) {
            if (demo) reactor_autopilot(&r);
            reactor_step(&r);
        }
        draw(&r);
        nap(1000 / STEPS);
    }
    fputs("\033[?25h\033[?1049l", stdout);
    screen_close();
    static const char *const endings[] = {"You left. The reactor did not notice yet.", "MELTDOWN. The core is on its way to the other side of the planet.",
                                          "BANG. The pressure found a way out, through the roof.", "FIRED. The city sat in the dark for too long.", "YOU SURVIVED THE SHIFT. The goblin is proud."};
    printf("%s\n%.1f MWh in %d seconds, shift number %u\n", endings[r.ending], r.energy, r.time / STEPS, seed);
    return 0;
}
