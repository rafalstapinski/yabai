static void window_manager_validate_windows_on_space(struct window_manager *wm, struct view *view, uint32_t *window_list, int window_count)
{
    int view_window_count;
    uint32_t *view_window_list = view_find_window_list(view, &view_window_count);

    for (int i = 0; i < view_window_count; ++i) {
        bool found = false;

        for (int j = 0; j < window_count; ++j) {
            if (view_window_list[i] == window_list[j]) {
                found = true;
                break;
            }
        }

        if (!found) {
            struct window *window = window_manager_find_window(wm, view_window_list[i]);
            if (!window) continue;

            // The visible-window list can temporarily omit a window exiting
            // native fullscreen even after it has rejoined this user space.
            // Absence from that list alone is not evidence of lost membership.
            // Preserve the existing node (and split) while the window remains
            // eligible and belongs here; hidden/minimized/fullscreen or moved
            // windows must still be removed.
            if (!window_check_flag(window, WINDOW_FULLSCREEN) &&
                window_manager_should_manage_window(window) &&
                window_space(window->id) == view->sid) continue;

            // Batch tree modifications; the caller flushes the final layout.
            view_remove_window_node(view, window);
            window_manager_adjust_layer(window, LAYER_NORMAL);
            window_manager_remove_managed_window(wm, window->id);
            window_manager_purify_window(wm, window);

            view_set_flag(view, VIEW_IS_DIRTY);
        }
    }
}
