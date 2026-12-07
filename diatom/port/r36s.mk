# Diatom's R36S port (port/r36s.c): the Pixel 2's with the R36S's keys, so
# the Pixel 2's libraries and files (port/pixel2.mk).
#
# SELECT alone held two seconds opens MENU: the R36H is an R36S with no FN
# key, and ZyperOS's launcher does the same on its screens (its
# src/device/r36s_profile.c, select_hold_menu).
CFLAGS += -DDIATOM_SELECT_MENU_MS=1000
include port/pixel2.mk
