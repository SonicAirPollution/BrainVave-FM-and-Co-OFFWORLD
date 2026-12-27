/* SPDX-License-Identifier: MPL-2.0
 * Compile the published BrainVave module as its own translation unit. */
#define app_init bv_core_init
#define app_frame bv_core_frame
#define app_input_only bv_core_input
#define app_ui_init bv_core_ui
#define app_panic bv_core_panic
#define app_render bv_core_render
#define app_say bv_core_say
#define app_expect bv_core_expect
#define app_host_reboot bv_core_host_reboot
#define plat_store_save bv_safe_store_save
#include "module/port.c"
