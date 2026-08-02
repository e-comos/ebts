/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025,2026 Saladin5101
 */
#ifndef USER_H
#define USER_H

#include "../config.h"

void        user_system_init(void);
const char *user_get_current(void);
void        user_list_all(void);
void        user_prompt_login(void);

#endif