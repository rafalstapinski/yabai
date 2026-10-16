// Deterministic activation-path tests. Compile the production orchestration
// against fakes for AX discovery and space reconciliation; no desktop required.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct application { const char *name; };
struct space_manager { uint64_t current_space_id; };
struct window_manager { struct application **applications_to_refresh; };

static struct {
    int pending_count;
    int discoveries;
    int reconciliations;
    int refresh_index;
    bool fully_resolved;
    bool mission_control;
    bool user_space;
    bool discovered_before_reconciliation;
    uint64_t reconciled_space;
} fixture;

#define buf_len(list) ((list) ? fixture.pending_count : 0)
#define debug(...) ((void) 0)

static bool window_manager_add_existing_application_windows(struct space_manager *sm, struct window_manager *wm, struct application *application, int index)
{
    (void) sm; (void) wm; (void) application;
    ++fixture.discoveries;
    fixture.refresh_index = index;
    // Real discovery may resolve some windows without resolving every window.
    // Successful discovery also removes the application from the pending list.
    if (fixture.fully_resolved) --fixture.pending_count;
    return fixture.fully_resolved;
}

static bool mission_control_is_active(void) { return fixture.mission_control; }
static bool space_is_user(uint64_t sid) { (void) sid; return fixture.user_space; }
static void window_manager_validate_and_check_for_windows_on_space(struct space_manager *sm, struct window_manager *wm, uint64_t sid)
{
    (void) sm; (void) wm;
    ++fixture.reconciliations;
    fixture.reconciled_space = sid;
    fixture.discovered_before_reconciliation = fixture.discoveries == 1;
}

#include "../../src/window_manager_refresh.c"

static int failures;
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "%s:%d: %s\n", __func__, __LINE__, #condition); ++failures; } } while (0)

static void reset(void)
{
    memset(&fixture, 0, sizeof(fixture));
    fixture.pending_count = 1;
    fixture.fully_resolved = true;
    fixture.user_space = true;
}

static void discovered_windows_are_reconciled(bool fully_resolved)
{
    reset();
    fixture.fully_resolved = fully_resolved;
    struct application app = { "late AX application" };
    struct application *pending[] = { &app };
    struct window_manager wm = { pending };
    struct space_manager sm = { 42 };
    window_manager_refresh_application_on_activation(&sm, &wm, &app);
    CHECK(fixture.discoveries == 1);
    CHECK(fixture.reconciliations == 1);
    CHECK(fixture.discovered_before_reconciliation);
    CHECK(fixture.reconciled_space == 42);
}

static void ordinary_activation_does_not_reconcile(void)
{
    reset();
    struct application app = { "already resolved" }, other = { "pending" };
    struct application *pending[] = { &other };
    struct window_manager wm = { pending };
    struct space_manager sm = { 42 };
    window_manager_refresh_application_on_activation(&sm, &wm, &app);
    CHECK(fixture.discoveries == 0);
    CHECK(fixture.reconciliations == 0);
    wm.applications_to_refresh = NULL;
    window_manager_refresh_application_on_activation(&sm, &wm, &app);
    CHECK(fixture.discoveries == 0);
    CHECK(fixture.reconciliations == 0);
}

static void refreshes_only_the_activated_application(void)
{
    reset();
    fixture.pending_count = 2;
    struct application other = { "other" }, app = { "active" };
    struct application *pending[] = { &other, &app };
    struct window_manager wm = { pending };
    struct space_manager sm = { 42 };
    window_manager_refresh_application_on_activation(&sm, &wm, &app);
    CHECK(fixture.discoveries == 1);
    CHECK(fixture.refresh_index == 1);
    CHECK(fixture.reconciliations == 1);
}

static void unsafe_space_is_not_reconciled(bool mission_control, bool user_space)
{
    reset();
    fixture.mission_control = mission_control;
    fixture.user_space = user_space;
    struct application app = { "active" };
    struct application *pending[] = { &app };
    struct window_manager wm = { pending };
    struct space_manager sm = { 42 };
    window_manager_refresh_application_on_activation(&sm, &wm, &app);
    CHECK(fixture.discoveries == 1);
    CHECK(fixture.reconciliations == 0);
}

int main(void)
{
    discovered_windows_are_reconciled(true);
    discovered_windows_are_reconciled(false);
    ordinary_activation_does_not_reconcile();
    refreshes_only_the_activated_application();
    unsafe_space_is_not_reconciled(true, true);
    unsafe_space_is_not_reconciled(false, false);
    printf("application refresh: 6 cases, %d failed assertions\n", failures);
    return failures ? 1 : 0;
}
