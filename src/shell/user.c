/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025,2026 Saladin5101
 */
#include "user.h"
#include "console.h"
#include <string.h>

#ifdef ECOMOS_BUILD
#include <slfd.h>

void user_system_init(void) {}

const char *user_get_current(void) {
    int lvl = whoami();
    switch (lvl) {
    case LV_HIGHEST: return "root";
    case LV_GENERAL: return "user";
    case LV_LOW:     return "restricted";
    case LV_GETTING: return "service";
    default:         return "unknown";
    }
}

void user_list_all(void) {
    console_printf("Current privilege: %s (ULA level %d)\n",
                   user_get_current(), whoami());
}

void user_prompt_login(void) {
    console_printf("Logged in as: %s\n", user_get_current());
}

#else
/* Dev build: minimal stub */
static const char *current = "user";
void user_system_init(void) {}
const char *user_get_current(void) { return current; }
void user_list_all(void) { console_printf("user (current)\n"); }
void user_prompt_login(void) {}
#endif