/* Portable C89/C99 source for VROOMM overlay 18 (trade-route creation,
 * selection, cargo editor, deletion, and lost-city rumor handler),
 * lifted from src/overlays/ovl_18.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Module-private data structures. */
struct Ovl18TradeRouteStop {
  int16_t colony_index;
  uint8_t packed_counts;
  uint8_t cargo_bytes[6];
  uint8_t reserved;
};

struct Ovl18TradeRouteRecord {
  uint8_t name[32];
  uint8_t transport_type;
  uint8_t stop_count;
  struct Ovl18TradeRouteStop stops[4];
};

struct Ovl18TradeRouteDialog {
  uint8_t pad_00[2];
  int16_t item_count;
  uint8_t pad_04[6];
  uint8_t flags;
  uint8_t pad_0b[23];
  int16_t row_height;
};

struct Ovl18RouteFontHeader {
  uint8_t height;
};

struct Ovl18Surface {
  uint16_t height;
  uint16_t stride;
  uint8_t *pixels;
};

struct Ovl18SpriteDescriptor {
  uint8_t pad_00[8];
  int16_t width;
  int16_t height;
};

struct Ovl18SpriteSheet {
  uint8_t header[0x36];
  struct Ovl18SpriteDescriptor descriptors[64];
};

/* Relocated trade-route table (SEG 1B22:0000, 12 records of 74 bytes). */
extern struct Ovl18TradeRouteRecord ovl18_trade_routes[]; /* SEG 1B22:0000 */

/* Overlay 18 DS globals and string resource keys. */
extern struct Ovl18TradeRouteRecord *ovl18_selected_route; /* DS:0x9E14 */
extern struct Ovl18TradeRouteStop *ovl18_selected_stop;    /* DS:0x9E18 */
extern int16_t selected_route_index;                       /* DS:0xA15C */
extern int16_t selected_stop_index;                        /* DS:0xA15E */
extern int16_t route_preview_unit;                         /* DS:0xA160 */
extern int16_t active_nation_word;                         /* DS:0x5394 */
extern int16_t view_nation_word;                           /* DS:0x5396 */
extern uint16_t nation_port_labels[4];                     /* DS:0x838C */
extern uint16_t nation_adjective_labels[4];                /* DS:0x8D42 */
extern uint16_t route_transport_labels[];                  /* DS:0x93DE */
extern uint16_t route_title_label;                         /* DS:0x93DE */
extern uint16_t route_name_label;                          /* DS:0x93E0 */
extern uint16_t route_type_label;                          /* DS:0x93E2 */
extern uint16_t route_stop_heading;                        /* DS:0x93E8 */
extern uint16_t route_unload_heading;                      /* DS:0x93EA */
extern uint16_t route_load_heading;                        /* DS:0x93EC */
extern uint16_t prev_next_label;                           /* DS:0x93AA */
extern uint16_t cancel_route_label;                        /* DS:0x93EE */
extern uint16_t cargo_name_labels[];                       /* DS:0x97C0 */
extern uint16_t route_done_label;                          /* DS:0x2E16 */
extern struct Ovl18RouteFontHeader *ovl18_route_font;      /* DS:0x089E */
extern struct Ovl18RouteFontHeader *ovl18_normal_font;     /* DS:0x268A */
extern struct Ovl18Surface ovl18_screen_surface;           /* DS:0x2DA8 */
extern struct Ovl18SpriteSheet *ovl18_cargo_sprites;       /* DS:0x083E */
extern int16_t route_mouse_x;                              /* DS:0x07E8 */
extern int16_t route_mouse_y;                              /* DS:0x07EA */
extern uint8_t route_editor_active;                        /* DS:0xA89D */
extern uint16_t route_click_pending;                       /* DS:0x07F4 */
extern int8_t last_route_choice;                           /* DS:0x1D69 */
extern uint8_t route_name_buffer[];                        /* DS:0x9820 */
extern uint8_t route_name_suffix[];                        /* DS:0x833C */
extern uint8_t game_dialog_group[];                        /* DS:0x087C */
extern uint8_t sail_port_key[];                            /* DS:0x1CEE */
extern uint8_t travel_place_key[];                         /* DS:0x1CF7 */
extern uint8_t trade_start_key[];                          /* DS:0x1D03 */
extern uint8_t no_routes_key[];                            /* DS:0x1D0E */
extern uint8_t no_matching_routes_key[];                   /* DS:0x1D18 */
extern uint8_t sea_stop_key[];                             /* DS:0x1D23 */
extern uint8_t land_stop_key[];                            /* DS:0x1D2C */
extern uint8_t stop_heading_text[];                        /* DS:0x1D38 */
extern uint8_t cargo_load_key[];                           /* DS:0x1D3D */
extern uint8_t cargo_unload_key[];                         /* DS:0x1D47 */
extern uint8_t trade_name_key[];                           /* DS:0x1D53 */
extern uint8_t trade_select_key[];                         /* DS:0x1D5D */
extern uint8_t too_many_routes_key[];                      /* DS:0x1D6A */
extern uint8_t route_type_key[];                           /* DS:0x1D74 */
extern uint8_t route_names_key[];                          /* DS:0x1D7E */
extern uint8_t route_duplicate_suffix[];                   /* DS:0x1D89 */
extern uint8_t new_route_name_key[];                       /* DS:0x1D8C */
extern uint8_t trade_delete_key[];                         /* DS:0x1D96 */
extern uint8_t route_delete_confirm_key[];                 /* DS:0x1DA2 */
extern uint16_t route_limit_arg;                           /* DS:0x9CB0 */
extern uint16_t route_limit_arg_high;                      /* DS:0x9CB2 */
extern uint8_t rumor_visits;                               /* DS:0x1DC6 */
extern uint8_t rumor_recruits;                             /* DS:0x1DC7 */
extern uint16_t rumor_random_seed;                         /* DS:0x83A6 */
extern uint8_t rumor_result_key[];                         /* DS:0x1DAE */
extern uint8_t burial_result_key[];                        /* DS:0x1DB7 */
extern uint8_t burial_penalty_key[];                       /* DS:0x1DBE */
extern uint16_t rumor_dialog_mode;                         /* DS:0x1F5E */
extern uint8_t rumor_event_scratch;                        /* DS:0x9CD2 */
extern uint8_t rumor_nation_limit[4];                      /* DS:0x9410 */
extern int16_t rumor_nearby_distance;                      /* DS:0x8DB8 */
extern uint16_t music_notify_flag;                         /* DS:0x00A2 */

/* Stride-indexed resident tables whose exact 16-bit record stride is preserved. */
extern uint8_t ovl18_unit_type_capacity_bytes[];           /* DS:0x5237, stride 14 */
extern uint8_t ovl18_player_status_bytes[];                /* DS:0x543E, stride 52 */
extern uint8_t ovl18_player_control_bytes[];               /* DS:0x543F, stride 52 */

/* Typed resident / cross-overlay helpers used by overlay 18. */
extern struct Ovl18TradeRouteDialog *ovl18_open_route_dialog(uint8_t *group, uint8_t *key, int16_t flags); /* 191F:0182 */
extern int16_t ovl18_show_route_message(uint8_t *group, uint8_t *key, int16_t flags); /* 181F:0998 */
extern void ovl18_add_route_dialog_item(struct Ovl18TradeRouteDialog *dialog, uint8_t *caption, int16_t choice); /* 191F:0176 */
extern int16_t ovl18_run_route_dialog(struct Ovl18TradeRouteDialog *dialog); /* 191F:016A */
extern void ovl18_free_route_dialog(struct Ovl18TradeRouteDialog *dialog); /* 191F:01A8 */
extern void ovl18_highlight_route_choice(struct Ovl18TradeRouteDialog *dialog, int16_t choice); /* 191F:08EC */
extern void ovl18_disable_route_choice(struct Ovl18TradeRouteDialog *dialog, int16_t choice, int16_t disabled); /* 191F:01B6 */
extern void ovl18_append_route_label(uint8_t *dst, uint16_t resource_id); /* 181F:016E */
extern int16_t ovl18_draw_route_text(uint8_t *text, int16_t x, int16_t y, int16_t color); /* 181F:013C */
extern void ovl18_draw_route_centered(uint8_t *text, int16_t x, int16_t width, int16_t y, int16_t color); /* 181F:0100 */
extern int16_t ovl18_measure_text(uint8_t *text); /* 181F:0114 (buf_find_089E) */
extern void ovl18_fill_surface(uint8_t color, struct Ovl18Surface *surface); /* 181F:0484 */
extern void ovl18_draw_hline_clipped(int16_t x1, int16_t x2, int16_t y, uint8_t color, struct Ovl18Surface *surface); /* 191F:08BC */
extern void ovl18_draw_vline_clipped(int16_t x, int16_t y1, int16_t y2, uint8_t color, struct Ovl18Surface *surface); /* 191F:08B2 */
extern void ovl18_draw_sprite_clipped(int16_t sprite_index, int16_t x, struct Ovl18Surface *surface, int16_t y, struct Ovl18SpriteSheet *sheet); /* 181F:0254 */
extern void ovl18_draw_rect_outline(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t color, struct Ovl18Surface *surface); /* 181F:00CE */
extern void ovl18_present_rect(int16_t src_x, int16_t src_y, int16_t dst_x, int16_t height, int16_t width, int16_t dst_y); /* 181F:00E2 */
extern void ovl18_set_route_dialog_font(struct Ovl18RouteFontHeader *font, uint16_t style); /* 1A1F:07C4 */
extern int16_t ovl18_route_dialog_text_input(uint8_t *group, uint8_t *key, uint8_t *caption, int16_t maximum); /* 191F:0120 */
extern void ovl18_set_dialog_numeric_arg(int16_t argument, int32_t value); /* 181F:09AE */
extern void ovl18_set_dialog_resource_arg(int16_t argument, uint16_t resource); /* 181F:0438 */
extern int16_t ovl18_rumor_find_nearby(int16_t x, int16_t y, int16_t flags, int16_t colony); /* 181F:0D84 */
extern void ovl18_rumor_step(int16_t mode, int16_t value); /* 191F:0D2C */
extern void ovl18_route_editor_initial_hook(void); /* 181F:047A */
extern int16_t ovl18_route_name_count(uint8_t *token); /* 0D1D:08F6 */
extern void ovl18_seed_game_random(uint16_t seed); /* 181F:04CA */
extern int16_t ovl18_route_delete_confirmation(uint8_t *key); /* 181F:03FE */
extern void ovl18_rumor_refresh_region(int16_t x, int16_t y, int16_t width, int16_t height, int16_t flag); /* 181F:09BA */
extern void ovl18_wait_for_mouse_release(int16_t mode, int16_t active); /* 181F:045C */

/* Forward declarations for intra-overlay calls. */
void select_trade_route_record(int16_t index);
void select_trade_route_stop(int16_t index);
uint8_t *get_trade_stop_name(int16_t index);
int16_t is_trade_colony_accessible(int16_t colony, int16_t unit);
int16_t choose_trade_route_colony(int16_t unit, int16_t selection, int16_t exclude_current, int16_t allow_remove);
uint8_t *get_route_cargo_byte_address(int16_t cargo_slot);
int16_t get_stop_cargo_count(int16_t load_column);
void set_stop_cargo_count(int16_t load_column, int16_t count);
int16_t get_stop_cargo_type(int16_t cargo_slot);
void set_stop_cargo_type(int16_t cargo_slot, int16_t cargo);
void set_stop_colony(int16_t colony);
void remove_trade_route_stop(int16_t index);
void remove_route_record_and_reindex_units(int16_t removed);
int16_t choose_trade_route_dialog(int16_t filter, int16_t selection, uint8_t *key);
int16_t choose_trade_stop_dialog(int16_t selection);
void draw_trade_route_editor(void);
void choose_or_edit_trade_stop(void);
int16_t choose_trade_cargo_dialog(uint8_t *key);
void edit_trade_cargo_column(int16_t load_column);
void handle_trade_grid_click(void);
void handle_trade_editor_click(void);
void edit_trade_route_dialog(int16_t index);
void create_trade_route_dialog(void);
void delete_trade_route_dialog(void);
void resolve_lost_city_rumor(int16_t unit, int16_t tile_x, int16_t tile_y);

/* 1. select_trade_route_record (0000:0000) */
void select_trade_route_record(int16_t index) {
  selected_route_index = index;
  ovl18_selected_route = &ovl18_trade_routes[index];
}

/* 2. select_trade_route_stop (0000:001A) */
void select_trade_route_stop(int16_t index) {
  selected_stop_index = index;
  ovl18_selected_stop = &ovl18_selected_route->stops[index];
}

/* 3. get_trade_stop_name (0000:0040) */
uint8_t *get_trade_stop_name(int16_t index) {
  int16_t colony_id = ovl18_selected_route->stops[index].colony_index;
  if (colony_id == 999) {
    return find_nth_string_in_buf(nation_port_labels[active_nation_word]);
  }
  return colony_array[colony_id].name;
}

/* 4. is_trade_colony_accessible (0000:0094) */
int16_t is_trade_colony_accessible(int16_t colony, int16_t unit) {
  int16_t eligible = 0;
  uint8_t region;

  if (colony != 999) {
    select_colony((uint8_t)colony);
    if (current_colony->nation != active_nation) {
      return 0;
    }
  }

  if (unit < 0) {
    return 1;
  }

  if (Unit[unit].type >= 13 && Unit[unit].type <= 18) {
    /* Naval transport: compare ocean-region connectivity. */
    if (!link_tile_in_bounds(Unit[unit].x, Unit[unit].y)) {
      region = screen_read_c_nibble((uint8_t)(map_size_x - 2), 1);
    } else if (find_best_adjacent_terrain(Unit[unit].x, Unit[unit].y) != 0) {
      region = screen_read_c_nibble((uint8_t)best_adjacent_x, (uint8_t)best_adjacent_y);
    } else {
      region = screen_read_c_nibble(Unit[unit].x, Unit[unit].y);
    }

    if (colony == 999) {
      if (screen_read_c_nibble((uint8_t)(map_size_x - 2), 1) == region) {
        eligible = 1;
      }
    } else if (find_best_adjacent_terrain(current_colony->x, current_colony->y) != 0) {
      if (screen_read_c_nibble((uint8_t)best_adjacent_x, (uint8_t)best_adjacent_y) == region) {
        eligible = 1;
      }
    }
  } else {
    /* Land transport: compare continent-region connectivity. */
    region = screen_read_c_nibble(Unit[unit].x, Unit[unit].y);
    if (screen_read_c_nibble(current_colony->x, current_colony->y) == region) {
      eligible = 1;
    }
  }

  return eligible;
}

/* 5. choose_trade_route_colony (0000:01C6) */
int16_t choose_trade_route_colony(int16_t unit, int16_t selection, int16_t exclude_current, int16_t allow_remove) {
  struct Ovl18TradeRouteDialog *dialog = NULL;
  uint8_t caption[80];
  int16_t choice = 0;
  int16_t colony_matches = 0;
  int16_t colony_index;
  int16_t page_count;
  int16_t page;
  int16_t page_capacity;
  int16_t page_first;
  int16_t page_last;
  int16_t visible_index;
  int16_t at_current;

  for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
    if (is_trade_colony_accessible(colony_index, unit) != 0) {
      ++colony_matches;
    }
  }

  page_count = 1;
  page = 0;
  if (colony_matches > 10) {
    page_count = (int16_t)((colony_matches + 9) / 10);
    page_capacity = 10;
  } else {
    page_capacity = (int16_t)(colony_matches + 1);
  }

  do {
    uint8_t *dialog_key;
    if (unit < 0) {
      dialog_key = trade_start_key;
    } else if (Unit[unit].type >= 13 && Unit[unit].type <= 18) {
      dialog_key = sail_port_key;
    } else {
      dialog_key = travel_place_key;
    }

    dialog = ovl18_open_route_dialog(game_dialog_group, dialog_key, 0);
    if (dialog == NULL) {
      break;
    }

    page_first = (int16_t)(page_capacity * page);
    page_last = (int16_t)(page_first + page_capacity - 1);
    visible_index = 0;
    dialog->row_height = 10;
    dialog->flags |= 1;

    if (page > 0) {
      ovl18_add_route_dialog_item(dialog, find_nth_string_in_buf(prev_next_label), 997);
    }

    if (unit >= 0 && Unit[unit].type >= 13 && Unit[unit].type <= 18 &&
        is_trade_colony_accessible(999, unit) != 0) {
      if (page == 0) {
        caption[0] = 0;
        ovl18_append_route_label(caption, nation_port_labels[active_nation_word]);
        ovl_dispatch_50(caption);
        ovl_dispatch_5E(caption);
        ovl18_append_route_label(caption, nation_adjective_labels[active_nation_word]);
        ovl_dispatch_60(caption);
        ovl18_add_route_dialog_item(dialog, caption, 1000);
        if (selection == 999) {
          ovl18_highlight_route_choice(dialog, 1000);
        }
      }
      ++visible_index;
    }

    for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
      if (is_trade_colony_accessible(colony_index, unit) == 0) {
        continue;
      }
      if (visible_index >= page_first && visible_index <= page_last) {
        at_current = 0;
        if (Unit[unit].x == current_colony->x && Unit[unit].y == current_colony->y) {
          at_current = 1;
        }
        if (exclude_current == 0) {
          at_current = 0;
        }
        if (at_current != 0 && (Unit[unit].type < 13 || Unit[unit].type > 18)) {
          ++visible_index;
          continue;
        }
        ovl18_add_route_dialog_item(dialog, current_colony->name, (int16_t)(colony_index + 1));
        if (at_current != 0) {
          ovl18_disable_route_choice(dialog, (int16_t)(colony_index + 1), 1);
        } else if (colony_index == selection) {
          ovl18_highlight_route_choice(dialog, (int16_t)(colony_index + 1));
        }
      }
      ++visible_index;
    }

    if (page < page_count - 1) {
      ovl18_add_route_dialog_item(dialog, find_nth_string_in_buf(prev_next_label), 998);
    } else if (allow_remove != 0) {
      ovl18_add_route_dialog_item(dialog, find_nth_string_in_buf(cancel_route_label), 1001);
    }

    if (dialog->item_count < 1) {
      break;
    }

    choice = ovl18_run_route_dialog(dialog);
    ovl18_free_route_dialog(dialog);
    dialog = NULL;

    if (choice == 997) {
      --page;
    }
    if (choice == 998) {
      ++page;
    }
  } while (choice == 997 || choice == 998);

  if (dialog != NULL) {
    ovl18_free_route_dialog(dialog);
  }
  return (int16_t)(choice - 1);
}

/* 6. get_route_cargo_byte_address (0000:04F0) */
uint8_t *get_route_cargo_byte_address(int16_t cargo_slot) {
  if (cargo_slot >= 6) {
    cargo_slot = (int16_t)(cargo_slot - 6);
    return &ovl18_selected_stop->cargo_bytes[cargo_slot >> 1];
  }
  return &ovl18_selected_stop->cargo_bytes[3 + (cargo_slot >> 1)];
}

/* 7. get_stop_cargo_count (0000:0522) */
int16_t get_stop_cargo_count(int16_t load_column) {
  if (load_column != 0) {
    return (int8_t)ovl18_selected_stop->packed_counts >> 4;
  }
  return (int8_t)(ovl18_selected_stop->packed_counts & 15);
}

/* 8. set_stop_cargo_count (0000:0548) */
void set_stop_cargo_count(int16_t load_column, int16_t count) {
  if (load_column != 0) {
    ovl18_selected_stop->packed_counts = (uint8_t)((ovl18_selected_stop->packed_counts & 0x0F) | ((uint8_t)count << 4));
  } else {
    ovl18_selected_stop->packed_counts = (uint8_t)((ovl18_selected_stop->packed_counts & 0xF0) | ((uint8_t)count & 0x0F));
  }
}

/* 9. get_stop_cargo_type (0000:057A) */
int16_t get_stop_cargo_type(int16_t cargo_slot) {
  uint8_t packed = *get_route_cargo_byte_address(cargo_slot);
  if ((cargo_slot & 1) != 0) {
    packed >>= 4;
  } else {
    packed &= 0x0F;
  }
  return packed;
}

/* 10. set_stop_cargo_type (0000:05AA) */
void set_stop_cargo_type(int16_t cargo_slot, int16_t cargo) {
  uint8_t *addr = get_route_cargo_byte_address(cargo_slot);
  uint8_t packed = *addr;
  if ((cargo_slot & 1) != 0) {
    packed = (uint8_t)((packed & 0x0F) | ((uint8_t)cargo << 4));
  } else {
    packed = (uint8_t)((packed & 0xF0) | ((uint8_t)cargo & 0x0F));
  }
  *addr = packed;
}

/* 11. set_stop_colony (0000:05EC) */
void set_stop_colony(int16_t colony) {
  ovl18_selected_stop->colony_index = colony;
  set_stop_cargo_count(1, 0);
  set_stop_cargo_count(0, 0);
}

/* 12. remove_trade_route_stop (0000:060E) */
void remove_trade_route_stop(int16_t index) {
  int16_t unit_index;
  int16_t stop_index;

  for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
    if ((Unit[unit_index].owner & 0x0F) != active_nation) {
      continue;
    }
    if (ovl18_unit_type_capacity_bytes[(uint16_t)Unit[unit_index].type * 14] == 0) {
      continue;
    }
    if (get_unit_field15_lo((uint8_t)unit_index) != selected_route_index) {
      continue;
    }
    stop_index = get_unit_field15_hi((uint8_t)unit_index);
    if (stop_index >= index) {
      --stop_index;
      if (stop_index < 0) {
        stop_index = 0;
      }
      set_unit_field15_hi((uint8_t)unit_index, (uint8_t)stop_index);
    }
  }

  for (stop_index = index; stop_index < (int16_t)ovl18_selected_route->stop_count - 1; ++stop_index) {
    ovl18_selected_route->stops[stop_index] = ovl18_selected_route->stops[stop_index + 1];
  }
  --ovl18_selected_route->stop_count;
}

/* 13. remove_route_record_and_reindex_units (0000:06C2) */
void remove_route_record_and_reindex_units(int16_t removed) {
  int16_t unit_index;
  int16_t route_index;

  for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
    int16_t assigned_route;
    if ((Unit[unit_index].owner & 0x0F) != active_nation) {
      continue;
    }
    if (ovl18_unit_type_capacity_bytes[(uint16_t)Unit[unit_index].type * 14] == 0) {
      continue;
    }
    assigned_route = get_unit_field15_lo((uint8_t)unit_index);
    if (assigned_route == removed) {
      set_unit_field15_lo((uint8_t)unit_index, 0);
      set_unit_field15_hi((uint8_t)unit_index, 0);
      if (Unit[unit_index].order == 2) {
        Unit[unit_index].order = 0;
      }
    } else if (assigned_route > removed) {
      set_unit_field15_hi((uint8_t)unit_index, (uint8_t)(assigned_route - 1));
    }
  }

  for (route_index = removed; route_index < (int16_t)trade_route_count - 1; ++route_index) {
    ovl18_trade_routes[route_index] = ovl18_trade_routes[route_index + 1];
  }
  --trade_route_count;
}

/* 14. choose_trade_route_dialog (0000:0796) */
int16_t choose_trade_route_dialog(int16_t filter, int16_t selection, uint8_t *key) {
  int16_t result = -1;
  int16_t matching_count = 0;
  int16_t route_index;
  int16_t chosen_item;
  uint8_t caption[80];
  struct Ovl18TradeRouteDialog *dialog = NULL;

  if ((int16_t)trade_route_count < 1) {
    ovl18_show_route_message(game_dialog_group, no_routes_key, 0);
    return result;
  }

  dialog = ovl18_open_route_dialog(game_dialog_group, key, 0);
  if (dialog == NULL) {
    return result;
  }

  dialog->flags |= 1;
  dialog->row_height = 10;

  for (route_index = 0; route_index < (int16_t)trade_route_count; ++route_index) {
    select_trade_route_record(route_index);
    if (filter != 0) {
      uint8_t expected_type = (filter == 2) ? 1 : 0;
      if (ovl18_selected_route->transport_type != expected_type) {
        continue;
      }
    }

    caption[0] = 0;
    append_int_to_buf(caption, (int16_t)(route_index + 1));
    ovl_dispatch_58(caption);
    crt_far_strcat(caption, ovl18_selected_route->name);
    ovl18_add_route_dialog_item(dialog, caption, (int16_t)(route_index + 1));
    ++matching_count;
    if (selection == route_index) {
      ovl18_highlight_route_choice(dialog, (int16_t)(route_index + 1));
    }
  }

  if (matching_count == 0) {
    int16_t expected = (filter == 2) ? 1 : 0;
    int16_t label_index = (expected == (int16_t)ovl18_selected_route->transport_type) ? 3 : 4;
    ovl_23_thunk_0438(0, route_transport_labels[label_index]);
    ovl18_show_route_message(game_dialog_group, no_matching_routes_key, 0);
  } else {
    chosen_item = ovl18_run_route_dialog(dialog);
    if (chosen_item > 0) {
      result = (int16_t)(chosen_item - 1);
    }
  }

  if (dialog != NULL) {
    ovl18_free_route_dialog(dialog);
  }
  return result;
}

/* 15. choose_trade_stop_dialog (0000:090A) */
int16_t choose_trade_stop_dialog(int16_t selection) {
  int16_t result = -1;
  struct Ovl18TradeRouteDialog *dialog;
  uint8_t *dialog_key;
  int16_t stop_index;

  dialog_key = (ovl18_selected_route->transport_type != 0) ? sea_stop_key : land_stop_key;
  dialog = ovl18_open_route_dialog(game_dialog_group, dialog_key, 0);
  if (dialog != NULL) {
    int16_t item;
    dialog->flags |= 1;
    dialog->row_height = 10;

    for (stop_index = 0; stop_index < (int16_t)ovl18_selected_route->stop_count; ++stop_index) {
      int16_t choice_id = (int16_t)(stop_index + 1);
      ovl18_add_route_dialog_item(dialog, get_trade_stop_name(stop_index), choice_id);
      if (stop_index == selection) {
        ovl18_highlight_route_choice(dialog, choice_id);
      }
    }

    item = ovl18_run_route_dialog(dialog);
    if (item > 0) {
      result = (int16_t)(item - 1);
    }
    ovl18_free_route_dialog(dialog);
  }
  return result;
}

/* 16. draw_trade_route_editor (0000:09DA) */
void draw_trade_route_editor(void) {
  uint8_t caption[80];
  int16_t cargo_index;
  int16_t left_x;
  int16_t row_y;
  int16_t stop_index;
  int16_t cargo_type;
  int16_t text_x;
  int16_t icon_y;
  int16_t cargo_count;
  int16_t route_number;

  ovl18_fill_surface(34, &ovl18_screen_surface);

  crt_far_strcpy(caption, find_nth_string_in_buf(route_title_label));
  ovl_dispatch_50(caption);
  route_number = (int16_t)((ovl18_selected_route - ovl18_trade_routes) + 1);
  append_int_to_buf(caption, route_number);
  ovl18_draw_route_centered(caption, 0, 320, 5, 15);

  caption[0] = 0;
  ovl18_append_route_label(caption, route_name_label);
  ovl_dispatch_50(caption);
  left_x = 10;
  text_x = ovl18_draw_route_text(caption, left_x, 25, 15);
  ovl18_draw_route_text(ovl18_selected_route->name, text_x, 25, 15);

  row_y = (int16_t)((int16_t)ovl18_route_font->height + 27);
  caption[0] = 0;
  ovl18_append_route_label(caption, route_type_label);
  ovl_dispatch_50(caption);
  ovl18_draw_route_text(caption, 10, row_y, 15);

  caption[0] = 0;
  ovl18_append_route_label(caption, route_transport_labels[(ovl18_selected_route->transport_type < 1) ? 4 : 3]);
  ovl18_draw_route_text(caption, text_x, row_y, 15);

  row_y = (int16_t)(55 - (int16_t)ovl18_route_font->height);
  text_x = (int16_t)(ovl18_measure_text(stop_heading_text) + 10);
  ovl18_draw_route_text(find_nth_string_in_buf(route_stop_heading), text_x, row_y, 15);
  ovl18_draw_route_text(find_nth_string_in_buf(route_unload_heading), 125, row_y, 15);
  ovl18_draw_route_text(find_nth_string_in_buf(route_load_heading), 208, row_y, 15);

  row_y = 61;
  for (stop_index = 0; stop_index <= 4; ++stop_index) {
    icon_y = (int16_t)(stop_index * 20 + row_y);
    ovl18_draw_hline_clipped(0, 319, icon_y, 0, &ovl18_screen_surface);
  }
  ovl18_draw_vline_clipped(115, row_y, (int16_t)(row_y + 80), 0, &ovl18_screen_surface);
  ovl18_draw_vline_clipped(198, row_y, (int16_t)(row_y + 80), 0, &ovl18_screen_surface);

  for (stop_index = 0; stop_index < (int16_t)ovl18_selected_route->stop_count; ++stop_index) {
    select_trade_route_stop(stop_index);
    caption[0] = 0;
    append_int_to_buf(caption, (int16_t)(stop_index + 1));
    ovl_dispatch_58(caption);
    crt_far_strcat(caption, get_trade_stop_name(stop_index));
    icon_y = (int16_t)(row_y + 5);
    ovl18_draw_route_text(caption, 10, (int16_t)(icon_y + 3), 15);

    /* Unload column sprites. */
    text_x = 125;
    cargo_count = get_stop_cargo_count(0);
    for (cargo_index = 0; cargo_index < cargo_count; ++cargo_index) {
      cargo_type = get_stop_cargo_type(cargo_index);
      if (cargo_type >= 0) {
        ovl18_draw_sprite_clipped((int16_t)(cargo_type + 23), text_x, &ovl18_screen_surface, icon_y, ovl18_cargo_sprites);
        text_x = (int16_t)(text_x + ovl18_cargo_sprites->descriptors[23 + cargo_type].width + 2);
      }
    }

    /* Load column sprites. */
    text_x = 208;
    cargo_count = get_stop_cargo_count(1);
    for (cargo_index = 0; cargo_index < cargo_count; ++cargo_index) {
      cargo_type = get_stop_cargo_type((int16_t)(cargo_index + 6));
      if (cargo_type >= 0) {
        ovl18_draw_sprite_clipped((int16_t)(cargo_type + 23), text_x, &ovl18_screen_surface, icon_y, ovl18_cargo_sprites);
        text_x = (int16_t)(text_x + ovl18_cargo_sprites->descriptors[23 + cargo_type].width + 2);
      }
    }

    row_y = (int16_t)(row_y + 20);
  }

  ovl18_draw_rect_outline(280, 170, 309, 189, 0, &ovl18_screen_surface);
  icon_y = (int16_t)(180 - (int16_t)(ovl18_route_font->height >> 1));
  text_x = 280;
  ovl18_draw_route_centered(find_nth_string_in_buf(route_done_label), text_x, 30, icon_y, 15);
  ovl18_present_rect(0, 0, 0, 200, 320, 0);
}

/* 17. choose_or_edit_trade_stop (0000:0DD4) */
void choose_or_edit_trade_stop(void) {
  int16_t choice;
  int16_t stop_count = ovl18_selected_route->stop_count;

  if (selected_stop_index >= stop_count) {
    selected_stop_index = stop_count;
    select_trade_route_stop(stop_count);
    choice = choose_trade_route_colony(route_preview_unit, ovl18_selected_route->stops[0].colony_index, 0, 1);
    if (choice >= 0 && choice != 1000) {
      ++ovl18_selected_route->stop_count;
      set_stop_colony(choice);
    }
  } else {
    int16_t allow_remove = (ovl18_selected_route->stop_count > 1) ? 1 : 0;
    select_trade_route_stop(selected_stop_index);
    choice = choose_trade_route_colony(route_preview_unit, ovl18_selected_stop->colony_index, 0, allow_remove);
    if (choice >= 0) {
      if (choice == 1000) {
        remove_trade_route_stop(selected_stop_index);
      } else {
        ovl18_selected_stop->colony_index = choice;
      }
    }
  }

  draw_trade_route_editor();
}

/* 18. choose_trade_cargo_dialog (0000:0E80) */
int16_t choose_trade_cargo_dialog(uint8_t *key) {
  int16_t choice = 0;
  int16_t cargo_index;
  struct Ovl18TradeRouteDialog *dialog;

  ovl18_set_route_dialog_font(ovl18_route_font, 0x800);
  dialog = ovl18_open_route_dialog(game_dialog_group, key, 0);
  if (dialog != NULL) {
    dialog->flags |= 1;
    dialog->row_height = 10;
    for (cargo_index = 0; cargo_index < 16; ++cargo_index) {
      ovl18_add_route_dialog_item(dialog, find_nth_string_in_buf(cargo_name_labels[cargo_index]), (int16_t)(cargo_index + 1));
    }
    choice = ovl18_run_route_dialog(dialog);
    ovl18_free_route_dialog(dialog);
  }
  ovl18_set_route_dialog_font(ovl18_normal_font, 0x800);
  return (int16_t)(choice - 1);
}

/* 19. edit_trade_cargo_column (0000:0F2C) */
void edit_trade_cargo_column(int16_t load_column) {
  int16_t cargo_count;
  int16_t cargo_index;
  int16_t cargo_base;
  int16_t shift_index;
  int16_t cursor_x;
  int16_t selected_slot = -1;
  int16_t cargo_type;

  if (selected_stop_index >= (int16_t)ovl18_selected_route->stop_count) {
    draw_trade_route_editor();
    return;
  }

  cargo_base = (load_column != 0) ? 6 : 0;
  cursor_x = (load_column != 0) ? 208 : 125;
  cargo_count = get_stop_cargo_count(load_column);

  for (cargo_index = 0; cargo_index < cargo_count && selected_slot < 0; ++cargo_index) {
    cargo_type = get_stop_cargo_type((int16_t)(cargo_index + cargo_base));
    cursor_x = (int16_t)(cursor_x + ovl18_cargo_sprites->descriptors[23 + cargo_type].width + 2);
    if (cursor_x > route_mouse_x) {
      selected_slot = cargo_index;
    }
  }

  if (selected_slot >= 0) {
    for (shift_index = selected_slot; shift_index < cargo_count - 1; ++shift_index) {
      cargo_type = get_stop_cargo_type((int16_t)(shift_index + cargo_base + 1));
      set_stop_cargo_type((int16_t)(shift_index + cargo_base), cargo_type);
    }
    set_stop_cargo_count(load_column, (int16_t)(cargo_count - 1));
  } else if (cargo_count < 6) {
    ovl_23_thunk_0416(0, get_trade_stop_name(selected_stop_index));
    cargo_type = choose_trade_cargo_dialog((load_column != 0) ? cargo_load_key : cargo_unload_key);
    if (cargo_type >= 0) {
      set_stop_cargo_type((int16_t)(cargo_count + cargo_base), cargo_type);
      set_stop_cargo_count(load_column, (int16_t)(cargo_count + 1));
    }
  }

  draw_trade_route_editor();
}

/* 20. handle_trade_grid_click (0000:1064) */
void handle_trade_grid_click(void) {
  int16_t row = (int16_t)((route_mouse_y - 61) / 20);
  int16_t column = 0;

  if (row > 3) {
    row = 3;
  }
  select_trade_route_stop(row);

  if (route_mouse_x >= 115) {
    column = 1;
  }
  if (route_mouse_x >= 198) {
    column = 2;
  }

  if (column == 0) {
    choose_or_edit_trade_stop();
  } else if (column == 1 || column == 2) {
    edit_trade_cargo_column((column == 2) ? 1 : 0);
  }
}

/* 21. handle_trade_editor_click (0000:10D2) */
void handle_trade_editor_click(void) {
  uint8_t caption[80];

  if (route_mouse_y >= 61 && route_mouse_y < 141) {
    handle_trade_grid_click();
    return;
  }

  if (route_mouse_y >= 25 && route_mouse_y < (int16_t)(((int16_t)ovl18_route_font->height << 1) + 29)) {
    crt_far_strcpy(caption, ovl18_selected_route->name);
    if (ovl18_route_dialog_text_input(game_dialog_group, trade_name_key, caption, 31) == 0) {
      crt_far_strcpy(ovl18_selected_route->name, route_name_buffer);
      draw_trade_route_editor();
    }
    return;
  }

  if (route_mouse_y >= 170) {
    route_editor_active = 0;
  }
}

/* 22. edit_trade_route_dialog (0000:115C) */
void edit_trade_route_dialog(int16_t index) {
  int16_t tile_x;
  int16_t tile_y;

  if (index < 0) {
    index = choose_trade_route_dialog(0, (int16_t)last_route_choice, trade_select_key);
    if (index < 0) {
      return;
    }
  }

  last_route_choice = (int8_t)index;
  select_trade_route_record(index);
  select_trade_route_stop(0);

  if (ovl18_selected_stop->colony_index == 999) {
    tile_x = (int16_t)(active_nation_word - 20);
    tile_y = tile_x;
  } else {
    int16_t cid = ovl18_selected_stop->colony_index;
    tile_x = colony_array[cid].x;
    tile_y = colony_array[cid].y;
  }

  route_preview_unit = ovl_07_thunk_21CA(ovl18_selected_route->transport_type, tile_x, tile_y, (uint16_t)active_nation_word);
  draw_trade_route_editor();
  route_editor_active = 1;
  ovl18_route_editor_initial_hook();

  do {
    select_music_for_state();
    poll_mouse_input_state();
    if (keyboard_buffer_has_key() != 0) {
      int16_t key = read_key();
      if (key == 13 || key == 27) {
        route_editor_active = 0;
      }
    }
    if (route_click_pending != 0) {
      handle_trade_editor_click();
    }
    ovl18_wait_for_mouse_release(0, (int16_t)(int8_t)route_editor_active);
  } while (route_editor_active != 0);

  delete_unit_from_array((uint8_t)(unit_count - 1));
  init_display_and_redraw();
}

/* 23. create_trade_route_dialog (0000:1250) */
void create_trade_route_dialog(void) {
  uint8_t caption[80];
  int16_t first_colony;
  int16_t route_type;
  int16_t sea_route;
  int16_t random_choice;
  int16_t alternatives;
  int16_t retry_index;
  int16_t duplicate_name;
  int16_t duplicate_found;
  int16_t route_index;

  if ((int16_t)trade_route_count >= 12) {
    route_limit_arg = 12;
    route_limit_arg_high = 0;
    ovl18_show_route_message(game_dialog_group, too_many_routes_key, 0);
    return;
  }

  ovl18_set_dialog_numeric_arg(0, 1);
  first_colony = choose_trade_route_colony(-1, -1, 0, 0);
  if (first_colony < 0) {
    return;
  }

  sea_route = find_best_adjacent_terrain(colony_array[first_colony].x, colony_array[first_colony].y);
  if (sea_route != 0) {
    route_type = ovl18_show_route_message(game_dialog_group, route_type_key, 0);
    if (route_type < 0) {
      return;
    }
    sea_route = (route_type == 1) ? 1 : 0;
  }

  crt_far_strcpy(caption, colony_array[first_colony].name);
  if (ovl_24_thunk_1928(game_dialog_group, route_names_key) == 0) {
    ovl_dispatch_50(caption);
    random_choice = ovl18_route_name_count(ovl_24_thunk_191C());
    ovl18_seed_game_random(rumor_random_seed);
    alternatives = random_in_range(1, (uint8_t)random_choice);
    for (retry_index = 0; retry_index < alternatives; ++retry_index) {
      ovl_24_thunk_191C();
    }
    crt_far_strcat(caption, route_name_suffix);

    duplicate_name = 0;
    do {
      duplicate_found = 0;
      for (retry_index = 0; duplicate_found == 0 && retry_index < (int16_t)trade_route_count; ++retry_index) {
        if (crt_far_strcmp(caption, ovl18_trade_routes[retry_index].name) == 0) {
          duplicate_found = 1;
          if (duplicate_name != 0) {
            uint16_t length = crt_near_string_length(caption);
            ++caption[length - 1];
          } else {
            crt_strcat(caption, route_duplicate_suffix);
            duplicate_name = 1;
          }
        }
      }
    } while (duplicate_found != 0);
  }

  if (ovl18_route_dialog_text_input(game_dialog_group, new_route_name_key, caption, 31) != 0) {
    return;
  }

  route_index = (int16_t)trade_route_count;
  select_trade_route_record(route_index);
  crt_far_strcpy(ovl18_selected_route->name, route_name_buffer);
  ovl18_selected_route->transport_type = (uint8_t)sea_route;
  ovl18_selected_route->stop_count = 2;

  select_trade_route_stop(0);
  set_stop_colony(first_colony);

  ovl18_set_dialog_numeric_arg(0, 2);
  first_colony = choose_trade_route_colony(-1, -1, 0, 0);
  if (first_colony < 0) {
    return;
  }

  select_trade_route_stop(1);
  set_stop_colony(first_colony);
  ++trade_route_count;
  edit_trade_route_dialog(route_index);
}

/* 24. delete_trade_route_dialog (0000:1486) */
void delete_trade_route_dialog(void) {
  int16_t selected;
  int16_t copy_index;
  int16_t unit_index;

  selected = choose_trade_route_dialog(0, 0, trade_delete_key);
  if (selected < 0) {
    return;
  }

  select_trade_route_record(selected);
  ovl_23_thunk_0416(0, ovl18_selected_route->name);
  if (ovl18_route_delete_confirmation(route_delete_confirm_key) != 1) {
    return;
  }

  for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
    if (ovl18_unit_type_capacity_bytes[(uint16_t)Unit[unit_index].type * 14] == 0) {
      continue;
    }
    copy_index = get_unit_field15_lo((uint8_t)unit_index);
    if (copy_index == selected) {
      set_unit_field15_lo((uint8_t)unit_index, 0);
      set_unit_field15_hi((uint8_t)unit_index, 0);
      if (Unit[unit_index].order == 2) {
        Unit[unit_index].order = 0;
      }
    } else if (copy_index > selected) {
      set_unit_field15_lo((uint8_t)unit_index, (uint8_t)(copy_index - 1));
    }
  }

  for (copy_index = selected; copy_index < (int16_t)trade_route_count - 1; ++copy_index) {
    ovl18_trade_routes[copy_index] = ovl18_trade_routes[copy_index + 1];
  }
  --trade_route_count;
}

/* 25. resolve_lost_city_rumor (015F:0004) */
void resolve_lost_city_rumor(int16_t unit, int16_t tile_x, int16_t tile_y) {
  int16_t redraw_mode = 0;
  int16_t terrain_eligible;
  int16_t outcome;
  int16_t interactive;
  int16_t chance_roll;
  int16_t tile_changed = 0;
  int16_t terrain;
  int16_t gold_reward = 0;
  int16_t nearby_result;
  int16_t created_unit;
  int16_t repeat_index;
  uint8_t message_key[20];
  int16_t reroll_floor = 0;
  int16_t father_bonus = 0;
  int16_t tribe_index = -1;
  int16_t profession = 0;
  int16_t scout_skill;
  int16_t tribe_credit = 0;
  int16_t reward_kind;
  int16_t answer = 1;

  interactive = (active_nation_word == view_nation_word &&
                 active_nation_word < 4 &&
                 ovl18_player_control_bytes[(uint16_t)active_nation_word * 52] == 0) ? 1 : 0;

  scout_skill = (Unit[unit].type == 5) ? 1 : 0;
  if (scout_skill != 0 && Unit[unit].profession == 0x16) {
    ++scout_skill;
  }
  if (get_nation_bit_flag((uint8_t)active_nation_word, 7) != 0 && scout_skill != 0) {
    father_bonus = 1;
    ++scout_skill;
  }

  ++rumor_visits;
  ovl18_seed_game_random(rumor_random_seed);

reroll:
  outcome = random_in_range(1, 9);
  ++reroll_floor;
  if (reroll_floor > 3) {
    reroll_floor = 3;
  }
  if (outcome < reroll_floor) {
    outcome = reroll_floor;
  }

  chance_roll = (int16_t)(random_in_range(1, 100) + scout_skill * 10);
  terrain = get_terrain_type_ex((uint8_t)tile_x, (uint8_t)tile_y);

  if (outcome == 5) {
    if (random_in_range(1, (uint8_t)(scout_skill + 1)) != 1) {
      if (father_bonus != 0) {
        goto reroll;
      }
      outcome = 6;
    }
  }

  if (outcome == 8) {
    if (random_in_range(1, (uint8_t)(scout_skill + 1)) != 1) {
      if (father_bonus != 0) {
        goto reroll;
      }
      outcome = 6;
    }
  }

  if (outcome == 1) {
    terrain_eligible = (terrain < 24 && (int8_t)((uint8_t)terrain & 7) >= 4) ? 1 : 0;
    if (terrain_eligible == 0 || rumor_visits < 4) {
      if (father_bonus == 0) {
        outcome = (chance_roll <= 10) ? 5 : 6;
      }
    }
    if ((game_options & 1) != 0) {
      outcome = 2;
    }
  }

  if (outcome == 2) {
    if (terrain == 27 || terrain == 28 || (terrain < 24 && ((uint8_t)terrain & 7) == 1)) {
      terrain_eligible = 1;
    } else {
      terrain_eligible = 0;
    }
    if (father_bonus != 0 && random_in_range(0, 2) == 0) {
      terrain_eligible = 1;
    }
    if (terrain_eligible == 0 || rumor_visits < 1 || rumor_recruits >= 7) {
      if (chance_roll <= 10) {
        outcome = 5;
      } else if (chance_roll < 25) {
        outcome = 8;
      } else {
        outcome = 6;
      }
    } else {
      profession = (int16_t)((scout_skill + 2) * 10 + random_in_range(1, 20));
      unit = create_unit(10, (uint8_t)(Unit[unit].owner & 0x0F), Unit[unit].x, Unit[unit].y);
      if (unit < 0) {
        goto refresh_map;
      }
      Unit[unit].profession = (uint8_t)profession;
      redraw_mode = 1;
      tile_changed = 1;
      ++rumor_recruits;
      ovl_16_thunk_26EC((int16_t)(Unit[unit].owner & 0x0F));
    }
  }

  if (outcome == 8) {
    if (father_bonus != 0) {
      goto reroll;
    }
    nearby_result = ovl18_rumor_find_nearby(Unit[unit].x, Unit[unit].y, -1, -1);
    if (nearby_result <= 2) {
      tribe_index = (int16_t)current_colony_id;
      tribe_credit = (int16_t)(((int16_t)difficulty - scout_skill + 1) * 5 + random_in_range(1, 6));
      ovl18_set_dialog_resource_arg(0, (uint16_t)get_type_value_b_cached((uint8_t)current_colony_id_plus4));
      if ((colony_flag_byte_get((uint8_t)active_nation_word, (uint8_t)current_colony_id_plus4) & 32) == 0) {
        tribe_index = -1;
        outcome = 6;
      }
    } else {
      outcome = 6;
    }
  }

  if (outcome == 3) {
    int16_t roll_sum = (int16_t)(random_in_range(1, 8) + random_in_range(1, 8) + random_in_range(1, 8));
    gold_reward = (int16_t)(roll_sum * 10);
    if (scout_skill != 0) {
      gold_reward = (int16_t)(((scout_skill + 2) * gold_reward) >> 1);
    }
  }

  if (outcome == 7) {
    int16_t roll_sum = (int16_t)(random_in_range(1, 10) + random_in_range(1, 10) +
                                 random_in_range(1, 10) + random_in_range(1, 10));
    gold_reward = (int16_t)(roll_sum << 1);
  }

  if (outcome == 9) {
    rumor_event_scratch = 0;
    ovl_23_thunk_1AC8(0, 0, (uint16_t)active_nation_word);
  }

  if (outcome == 5) {
    if (rumor_nation_limit[active_nation_word] <= 4 &&
        wagon_train_limit_by_nation[active_nation_word] <= 2) {
      outcome = 6;
    }
    if (Unit[unit].type == 2 &&
        rumor_nation_limit[active_nation_word] <= 8 &&
        random_in_range(1, 2) == 1) {
      outcome = 6;
    }
    if ((ovl18_player_status_bytes[(uint16_t)active_nation_word * 52] & 0x40) == 0) {
      ovl18_player_status_bytes[(uint16_t)active_nation_word * 52] |= 0x40;
      outcome = 4;
    }
  }

  if (outcome == 5 && father_bonus != 0) {
    outcome = 6;
  }
  if (outcome == 6 && father_bonus != 0) {
    goto reroll;
  }

  ovl18_set_dialog_numeric_arg(0, (int32_t)gold_reward);
  ovl18_set_dialog_numeric_arg(1, (int32_t)(profession * 100));
  crt_strcpy(message_key, rumor_result_key);
  append_int_to_buf(message_key, outcome);

  if (interactive != 0) {
    if (outcome == 1) {
      request_music_track(55);
      dispatch_flag_action(8);
    } else if (outcome == 2) {
      request_music_track(60);
    } else if (outcome == 4) {
      request_music_track(51);
    } else if (gold_reward != 0) {
      set_word_009A(2);
      if (music_notify_flag == 0) {
        set_music_track_with_notify(2);
      }
    }

    rumor_dialog_mode = 3;
    answer = ovl18_show_route_message(game_dialog_group, message_key, 0);
  }

  if (tribe_credit != 0 && tribe_index >= 0) {
    trade_overlay_apply_credit(tribe_index, (int16_t)(Unit[unit].owner & 0x0F), tribe_credit, 0);
  }

  if (outcome == 4 && answer == 1) {
    tribe_index = -1;
    nearby_result = ovl18_rumor_find_nearby(tile_x, tile_y, -1, -1);
    if (nearby_result >= 0) {
      int16_t limit = (int16_t)((rumor_nearby_distance + 5) << scout_skill);
      if (random_in_range(1, (uint8_t)limit) <= 3) {
        tribe_index = (int16_t)((int16_t)current_tribe->nation - 4);
      }
    }
    if ((colony_flag_byte_get((uint8_t)active_nation_word, (uint8_t)current_colony_id_plus4) & 32) == 0) {
      tribe_index = -1;
    }

    if (chance_roll < 25) {
      reward_kind = 1;
      gold_reward = 0;
    } else if (chance_roll < 50 || (tribe_index < 0 && chance_roll < 65)) {
      int16_t roll_sum = (int16_t)(random_in_range(1, 8) + random_in_range(1, 8) + random_in_range(1, 8));
      reward_kind = 2;
      gold_reward = (int16_t)(roll_sum * 10);
    } else {
      reward_kind = 3;
      profession = (int16_t)((random_in_range(1, 8) + ((scout_skill + 5) << 1)) << 1);
      unit = create_unit(10, (uint8_t)(Unit[unit].owner & 0x0F), Unit[unit].x, Unit[unit].y);
      if (unit < 0) {
        goto refresh_map;
      }
      Unit[unit].profession = (uint8_t)profession;
      if (interactive != 0 && tribe_index < 0) {
        request_music_track(36);
      }
      ovl_16_thunk_26EC((int16_t)(Unit[unit].owner & 0x0F));
      redraw_mode = 1;
      tile_changed = 1;
    }

    ovl18_set_dialog_numeric_arg(0, (int32_t)gold_reward);
    ovl18_set_dialog_numeric_arg(1, (int32_t)(profession * 100));
    crt_strcpy(message_key, burial_result_key);
    append_int_to_buf(message_key, reward_kind);
    if (interactive != 0) {
      advance_turn_inner_18842(message_key, 3);
    }

    if (tribe_index >= 0) {
      if (interactive != 0) {
        request_music_track(50);
      }
      ovl18_set_dialog_resource_arg(0, (uint16_t)get_type_value_b_cached((uint8_t)(tribe_index + 4)));
      if (interactive != 0) {
        advance_turn_inner_18842(burial_penalty_key, 3);
      }
      trade_overlay_apply_credit(tribe_index, active_nation_word, 100, 0);
    }
  }

  switch (outcome) {
    case 1:
      ovl_04_thunk_0582((int16_t)(Unit[unit].owner & 0x0F));
      for (repeat_index = 0; repeat_index < 8; ++repeat_index) {
        ovl18_rumor_step(1, 0);
      }
      break;
    case 5:
      if (interactive != 0) {
        set_word_009A(1);
        if (music_notify_flag == 0) {
          set_music_track_with_notify(1);
        }
      }
      delete_unit_from_array((uint8_t)unit);
      tile_changed = 1;
      break;
    case 9:
      created_unit = create_unit(0, (uint8_t)(Unit[unit].owner & 0x0F), (uint8_t)tile_x, (uint8_t)tile_y);
      if (created_unit < 0) {
        goto refresh_map;
      }
      place_unit_at_own_coords((uint8_t)unit);
      break;
    default:
      break;
  }

  if (gold_reward != 0) {
    nation_array[active_nation_word].gold += (uint32_t)(int32_t)gold_reward;
  }

refresh_map:
  if (interactive != 0 && tile_changed != 0) {
    int16_t present = (redraw_mode == 0) ? 1 : 0;
    ovl18_rumor_refresh_region((int16_t)(tile_x - 3), (int16_t)(tile_y - 3), 7, 7, present);
    if (redraw_mode != 0) {
      copy_screen_to_vga(8);
    }
  }
}
