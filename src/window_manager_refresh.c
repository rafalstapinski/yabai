// An application can expose its AX windows only after it becomes active.
void window_manager_refresh_application_on_activation(struct space_manager *sm, struct window_manager *wm, struct application *application)
{
    for (int i = 0; i < buf_len(wm->applications_to_refresh); ++i) {
        if (application == wm->applications_to_refresh[i]) {
            debug("%s: %s has windows that are not yet resolved\n", __FUNCTION__, application->name);
            window_manager_add_existing_application_windows(sm, wm, application, i);

            // Discovery registers AX windows but does not insert them into a
            // tiling view. Reconcile here, just as SPACE_CHANGED does after a
            // refresh, instead of waiting for an unrelated space event.
            // A partial refresh can discover windows too: do not gate this on
            // the return value, which means all windows have been resolved.
            if (!mission_control_is_active() && space_is_user(sm->current_space_id)) {
                window_manager_validate_and_check_for_windows_on_space(sm, wm, sm->current_space_id);
            }
            break;
        }
    }
}
