#!/usr/bin/env python3
# Adds MAGIC POOM BALL to the POOM's menu (under THE GAMER). Safe to run more than once, and works
# whether or not other apps (like POOM BOX) were added before it.
import sys

path = sys.argv[1] if len(sys.argv) > 1 else "applications/poom_menu/src/poom_menu.c"
src = open(path, encoding="utf-8").read()
if "menu_magic_show" in src:
    if '{"MAGIC POOM", action_magic_}' in src:      # its old name
        open(path, "w", encoding="utf-8").write(src.replace('{"MAGIC POOM", action_magic_}', '{"MAGIC POOM BALL", action_magic_}'))
    print("MAGIC POOM BALL is already in the menu")
    sys.exit(0)

def insert_after(text, anchor, add):
    i = text.find(anchor)
    if i < 0:
        sys.exit("could not find: " + anchor.strip())
    i += len(anchor)
    return text[:i] + add + text[i:]

def insert_before(text, anchor, add):
    i = text.find(anchor)
    if i < 0:
        sys.exit("could not find: " + anchor.strip())
    return text[:i] + add + text[i:]

src = insert_after(src, '#include "menu_imu_monitor.h"\n', '#include "menu_magic.h"\n')
src = insert_before(src, "static const poom_menu_item_t s_apps_beast[] = {",
    "/**\n"
    " * @brief Internal helper for `action_magic`.\n"
    " *\n"
    " * @return void\n"
    " */\n"
    "static void action_magic_(void)\n"
    "{\n"
    "    detach_menu_();\n"
    "    vTaskDelay(pdMS_TO_TICKS(180U));\n"
    "    menu_magic_show();\n"
    "}\n\n")
src = insert_after(src, "static const poom_menu_item_t s_apps_gamer[] = {\n",
    '    {"MAGIC POOM BALL", action_magic_},\n')
open(path, "w", encoding="utf-8").write(src)
print("MAGIC POOM BALL added to the menu (THE GAMER)")
