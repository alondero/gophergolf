/* GopherGolf: what the generic runtime cannot know about this game. */
#include "runtime.h"
#include "wm.h"

/* A headless run has nobody to answer the Open Course dialog, so scripted tests get the first
 * course that was installed in the data folder. */
static int pick_course(char *out, int max) {
    static const char *names[] = {"Course 1(9_)", "Course 2(9_)", "Course 3(pb)", "Course 4(pb)", "Course 5(13_)", NULL};
    for (int i = 0; names[i]; i++) {
        snprintf(out, (size_t)max, "%s\\courses\\%s", plat_data_dir(), names[i]);
        FILE *f = fopen(out, "rb");
        if (f) {
            fclose(f);
            return 1;
        }
    }
    return 0;
}

/* GopherGolf's main window exactly fills the Mac screen below its menu bar, but it is still a
 * document window: keeping it out of the runtime's borderless full-screen presentation preserves
 * the native frame, menu bar and close button in windowed play. */
static int never_fullscreen(uint32_t w) {
    (void)w;
    return 0;
}

void gophergolf_init(void) {
    rt_headless_open_hook = pick_course;
    wm_fullscreen_hook = never_fullscreen;
}
