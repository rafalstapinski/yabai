// Exercise the production validator with a deterministic WindowServer trace:
// fullscreen exit -> tile -> temporarily absent from visible list -> visible.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define WINDOW_FULLSCREEN 2
#define LAYER_NORMAL 0
#define VIEW_IS_DIRTY 1
struct window { uint32_t id; uint64_t sid; bool eligible; int flags; };
struct view { uint64_t sid; uint32_t ids[2]; int count; int flags; };
struct window_manager { struct window *window; int removals; };

static uint32_t *view_find_window_list(struct view *view, int *count) { *count = view->count; return view->ids; }
static struct window *window_manager_find_window(struct window_manager *wm, uint32_t id) { return wm->window && wm->window->id == id ? wm->window : NULL; }
static struct window *queried_window;
static bool window_check_flag(struct window *window, int flag) { return (window->flags & flag) != 0; }
static bool window_manager_should_manage_window(struct window *window) { return window->eligible; }
static uint64_t window_space(uint32_t id) { return queried_window && queried_window->id == id ? queried_window->sid : 0; }
static void view_remove_window_node(struct view *view, struct window *window) { (void) window; --view->count; }
static void window_manager_adjust_layer(struct window *window, int layer) { (void) window; (void) layer; }
static void window_manager_remove_managed_window(struct window_manager *wm, uint32_t id) { (void) id; ++wm->removals; }
static void window_manager_purify_window(struct window_manager *wm, struct window *window) { (void) wm; (void) window; }
static void view_set_flag(struct view *view, int flag) { view->flags |= flag; }

#include "../../src/window_manager_validate.c"

static int failures;
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "%s:%d: %s\n", __func__, __LINE__, #condition); ++failures; } } while (0)

static void fullscreen_exit_retains_membership(void)
{
    struct window window = { 7, 42, true, 0 };
    struct window_manager wm = { &window, 0 };
    struct view view = { 42, { 7 }, 1, 0 };
    queried_window = &window;
    // AX says exit complete; the exit handler has tiled it. The visible list
    // temporarily omits it, but the window still belongs to this user space.
    window_manager_validate_windows_on_space(&wm, &view, NULL, 0);
    CHECK(wm.removals == 0);
    CHECK(view.count == 1);
    CHECK(view.flags == 0);
    // Later visible-list updates must not require a remove/reinsert cycle.
    uint32_t visible[] = { 7 };
    window_manager_validate_windows_on_space(&wm, &view, visible, 1);
    CHECK(wm.removals == 0);
    CHECK(view.count == 1);
}

static void absent_window_is_removed(uint64_t sid, bool eligible, int flags)
{
    struct window window = { 7, sid, eligible, flags };
    struct window_manager wm = { &window, 0 };
    struct view view = { 42, { 7 }, 1, 0 };
    queried_window = &window;
    window_manager_validate_windows_on_space(&wm, &view, NULL, 0);
    CHECK(wm.removals == 1);
    CHECK(view.count == 0);
    CHECK(view.flags == VIEW_IS_DIRTY);
}

int main(void)
{
    fullscreen_exit_retains_membership();
    absent_window_is_removed(99, true, 0); // moved to another space
    absent_window_is_removed(0, true, 0);  // no remaining space membership
    absent_window_is_removed(42, false, 0); // hidden/minimized/floating: ineligible
    absent_window_is_removed(42, true, WINDOW_FULLSCREEN); // fullscreen re-entry
    printf("window membership: 5 cases, %d failed assertions\n", failures);
    return failures ? 1 : 0;
}
