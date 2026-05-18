#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0xbd03ed67, "__ref_stack_chk_guard" },
	{ 0x7851be11, "__SCT__might_resched" },
	{ 0xde338d9a, "_raw_spin_lock" },
	{ 0xde338d9a, "_raw_spin_unlock" },
	{ 0x092a35a2, "_copy_to_user" },
	{ 0x7a5ffe84, "init_wait_entry" },
	{ 0x0db8d68d, "prepare_to_wait_event" },
	{ 0xc87f4bab, "finish_wait" },
	{ 0xd272d446, "schedule" },
	{ 0xd272d446, "__stack_chk_fail" },
	{ 0xe4de56b4, "__ubsan_handle_load_invalid_value" },
	{ 0x36a36ab1, "hrtimer_cancel" },
	{ 0xd5ad82a1, "misc_deregister" },
	{ 0xf46d5bf3, "mutex_lock" },
	{ 0xc01aafd2, "get_random_u32" },
	{ 0xf46d5bf3, "mutex_unlock" },
	{ 0x16ab4215, "__wake_up" },
	{ 0x5a844b26, "__x86_indirect_thunk_rax" },
	{ 0x49fc4616, "hrtimer_forward" },
	{ 0x092a35a2, "_copy_from_user" },
	{ 0xfe5422fa, "hrtimer_setup" },
	{ 0x5fa07cc0, "hrtimer_start_range_ns" },
	{ 0xbd03ed67, "random_kmalloc_seed" },
	{ 0xfaabfe5e, "kmalloc_caches" },
	{ 0xc064623f, "__kmalloc_cache_noprof" },
	{ 0xe54e0a6b, "__fortify_panic" },
	{ 0x1daffb7c, "add_device_randomness" },
	{ 0xcb8b6ec6, "kfree" },
	{ 0xd272d446, "__fentry__" },
	{ 0xe8213e80, "_printk" },
	{ 0xd272d446, "__x86_return_thunk" },
	{ 0x97acb853, "ktime_get" },
	{ 0x27683a56, "memset" },
	{ 0xaca12394, "misc_register" },
	{ 0x90a48d82, "__ubsan_handle_out_of_bounds" },
	{ 0xbebe66ff, "module_layout" },
};

static const u32 ____version_ext_crcs[]
__used __section("__version_ext_crcs") = {
	0xbd03ed67,
	0x7851be11,
	0xde338d9a,
	0xde338d9a,
	0x092a35a2,
	0x7a5ffe84,
	0x0db8d68d,
	0xc87f4bab,
	0xd272d446,
	0xd272d446,
	0xe4de56b4,
	0x36a36ab1,
	0xd5ad82a1,
	0xf46d5bf3,
	0xc01aafd2,
	0xf46d5bf3,
	0x16ab4215,
	0x5a844b26,
	0x49fc4616,
	0x092a35a2,
	0xfe5422fa,
	0x5fa07cc0,
	0xbd03ed67,
	0xfaabfe5e,
	0xc064623f,
	0xe54e0a6b,
	0x1daffb7c,
	0xcb8b6ec6,
	0xd272d446,
	0xe8213e80,
	0xd272d446,
	0x97acb853,
	0x27683a56,
	0xaca12394,
	0x90a48d82,
	0xbebe66ff,
};
static const char ____version_ext_names[]
__used __section("__version_ext_names") =
	"__ref_stack_chk_guard\0"
	"__SCT__might_resched\0"
	"_raw_spin_lock\0"
	"_raw_spin_unlock\0"
	"_copy_to_user\0"
	"init_wait_entry\0"
	"prepare_to_wait_event\0"
	"finish_wait\0"
	"schedule\0"
	"__stack_chk_fail\0"
	"__ubsan_handle_load_invalid_value\0"
	"hrtimer_cancel\0"
	"misc_deregister\0"
	"mutex_lock\0"
	"get_random_u32\0"
	"mutex_unlock\0"
	"__wake_up\0"
	"__x86_indirect_thunk_rax\0"
	"hrtimer_forward\0"
	"_copy_from_user\0"
	"hrtimer_setup\0"
	"hrtimer_start_range_ns\0"
	"random_kmalloc_seed\0"
	"kmalloc_caches\0"
	"__kmalloc_cache_noprof\0"
	"__fortify_panic\0"
	"add_device_randomness\0"
	"kfree\0"
	"__fentry__\0"
	"_printk\0"
	"__x86_return_thunk\0"
	"ktime_get\0"
	"memset\0"
	"misc_register\0"
	"__ubsan_handle_out_of_bounds\0"
	"module_layout\0"
;

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "DB00E9A0A87F74270DDFDFB");
