// An application can expose its AX windows only after it becomes active.
void window_manager_refresh_application_on_activation(struct space_manager *sm, struct window_manager *wm, struct application *application)
{
    for (int i = 0; i < buf_len(wm->applications_to_refresh); ++i) {
        if (application == wm->applications_to_refresh[i]) {
            debug("%s: %s has windows that are not yet resolved\n", __FUNCTION__, application->name);
            window_manager_add_existing_application_windows(sm, wm, application, i);
            break;
        }
    }
}
