// ui.h
lv_obj_t *label_extruder, *label_bed, *bar_progress, *label_state;

void ui_create() {
    lv_obj_t *scr = lv_scr_act();

    label_extruder = lv_label_create(scr);
    lv_obj_align(label_extruder, LV_ALIGN_TOP_LEFT, 20, 20);

    label_bed = lv_label_create(scr);
    lv_obj_align(label_bed, LV_ALIGN_TOP_LEFT, 20, 60);

    label_state = lv_label_create(scr);
    lv_obj_align(label_state, LV_ALIGN_TOP_LEFT, 20, 100);

    bar_progress = lv_bar_create(scr);
    lv_obj_set_size(bar_progress, 700, 30);
    lv_obj_align(bar_progress, LV_ALIGN_TOP_MID, 0, 160);
}

void ui_update() {
    lv_label_set_text_fmt(label_extruder, "Hotend: %.1f / %.1f C",
        printerState.extruder_temp, printerState.extruder_target);
    lv_label_set_text_fmt(label_bed, "Bed: %.1f / %.1f C",
        printerState.bed_temp, printerState.bed_target);
    lv_label_set_text_fmt(label_state, "State: %s", printerState.state.c_str());
    lv_bar_set_value(bar_progress, (int)(printerState.progress * 100), LV_ANIM_ON);
}