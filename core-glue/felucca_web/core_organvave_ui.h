/* SPDX-License-Identifier: GPL-3.0-only */
/* OrganVave's answers to the Felucca UI names the family's glue reads (fw_core.h's LEDs, ui_info, dump and
 * flash_sync), included right after the editor (FM1CORE_FW_EDITOR_AFTER, core_organvave.c), so that nothing of the
 * firmware sees them: OrganVave's ui.c keeps of Felucca's UI state only force, uboot, home, page and msg, and its
 * screen is organ_app.c's (oa_page). */

/* the PLAY key's green LED, as the FM-1's matrix has it (Felucca's ui_input.c: column 8, row 1); OrganVave lights
 * no such LED of its own */
#define LED_PLAY_GREEN ((8u << 3) | 1u)

/* ui_info's page title: organ_app.c's pages (oa_page, its comment) */
static const struct { const char *title; } fm1core_ov_pages[] = {
    {"HOME"}, {"DRAWBARS"}, {"PERC & VIB"}, {"ROTARY"}, {"DRIVE"}, {"REVERB"}, {"DELAY"}, {"EQ"}, {"ADVANCED EDIT"},
    {"HOME (LOWER / PEDAL)"},
};
#define cur_page() (&fm1core_ov_pages[oa_page < sizeof fm1core_ov_pages / sizeof fm1core_ov_pages[0] ? oa_page : 0])
/* ui_info's Felucca fields OrganVave has not: no MENU (0), a message showing while its text is set */
#define menu force * 0u
#define msg_t msg[0]

/* flash_sync's autosave: settings.c's, with Felucca's names except its quiet test (persist_quiet), always written
 * (no RESTORE LAST setting: power-on starts from the first factory preset, the autosave is kept up to date) */
#define autosave_quiet persist_quiet
