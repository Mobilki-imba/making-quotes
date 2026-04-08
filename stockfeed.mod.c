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
	{ 0xd272d446, "__x86_return_thunk" },
	{ 0xd272d446, "__stack_chk_fail" },
	{ 0xf5270aff, "misc_deregister" },
	{ 0xf46d5bf3, "mutex_lock" },
	{ 0xc01aafd2, "get_random_u32" },
	{ 0x9479a1e8, "strnlen" },
	{ 0xd70733be, "sized_strscpy" },
	{ 0xf46d5bf3, "mutex_unlock" },
	{ 0x40a621c5, "scnprintf" },
	{ 0x437e81c7, "simple_read_from_buffer" },
	{ 0xe54e0a6b, "__fortify_panic" },
	{ 0xd272d446, "__fentry__" },
	{ 0xc1e6c71e, "__mutex_init" },
	{ 0x680628e7, "ktime_get_real_ts64" },
	{ 0xd33d3223, "misc_register" },
	{ 0xe8213e80, "_printk" },
	{ 0xba157484, "module_layout" },
};

static const u32 ____version_ext_crcs[]
__used __section("__version_ext_crcs") = {
	0xd272d446,
	0xd272d446,
	0xf5270aff,
	0xf46d5bf3,
	0xc01aafd2,
	0x9479a1e8,
	0xd70733be,
	0xf46d5bf3,
	0x40a621c5,
	0x437e81c7,
	0xe54e0a6b,
	0xd272d446,
	0xc1e6c71e,
	0x680628e7,
	0xd33d3223,
	0xe8213e80,
	0xba157484,
};
static const char ____version_ext_names[]
__used __section("__version_ext_names") =
	"__x86_return_thunk\0"
	"__stack_chk_fail\0"
	"misc_deregister\0"
	"mutex_lock\0"
	"get_random_u32\0"
	"strnlen\0"
	"sized_strscpy\0"
	"mutex_unlock\0"
	"scnprintf\0"
	"simple_read_from_buffer\0"
	"__fortify_panic\0"
	"__fentry__\0"
	"__mutex_init\0"
	"ktime_get_real_ts64\0"
	"misc_register\0"
	"_printk\0"
	"module_layout\0"
;

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "49C97A49AE9CB60DA3B4C50");
