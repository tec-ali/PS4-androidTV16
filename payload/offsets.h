/*
 * offsets.h — per-firmware Orbis kernel offsets used to bootstrap ps4-kexec.
 *
 * The numbers are hardware/firmware facts discovered and published by the
 * PS4 Linux community (ps4boot/ps4-linux-loader, see CREDITS.md). They are
 * stored here as a plain lookup function rather than a pointer table so the
 * payload stays free of load-time relocations.
 *
 * Part of PS4 Android TV — (c) 2026 Ali, MIT licence.
 */
#ifndef ATV_OFFSETS_H
#define ATV_OFFSETS_H

#include "types.h"

struct fw_offsets {
	u16 version;        /* canonical firmware, e.g. 1352 for 13.52       */
	u64 printf;         /* kernel printf, used as early_printf by kexec  */
	u64 kmem_alloc;     /* kmem_alloc()                                  */
	u64 kernel_map;     /* the kernel_map global                         */
	u64 prot_patch_a;   /* first protection byte inside kmem_alloc       */
	u64 prot_patch_b;   /* second protection byte inside kmem_alloc      */
	u64 pstate;         /* pstate value applied before shutdown (Pro)    */
};

/* Offset of Xfast_syscall from the kernel base, identical on all firmwares. */
#define XFAST_SYSCALL_OFFSET 0x1c0ULL

/* Map firmware revisions that share a kernel build onto one canonical entry. */
static inline u16 fw_canonical(u16 fw)
{
	switch (fw) {
	case 701: case 702:   return 700;
	case 751: case 755:   return 750;
	case 801: case 803:   return 800;
	case 852:             return 850;
	case 904:             return 903;
	case 950: case 951:   return 960;
	case 1001:            return 1000;
	case 1070: case 1071: return 1050;
	case 1152:            return 1150;
	case 1202:            return 1200;
	case 1252:            return 1250;
	case 1304:            return 1302;
	default:              return fw;
	}
}

#define FW(v, p, ka, km, a, b, ps) \
	case v: o->version = v; o->printf = p; o->kmem_alloc = ka; \
		o->kernel_map = km; o->prot_patch_a = a; o->prot_patch_b = b; \
		o->pstate = ps; return 1;

/* Fill *o for canonical firmware `fw`; returns 0 if the firmware is unknown. */
static inline int fw_lookup(u16 fw, struct fw_offsets *o)
{
	switch (fw) {
	/*  fw     printf    kmem_alloc kernel_map  patch a   patch b   pstate  */
	FW( 505, 0x436040, 0x0FCC80, 0x1AC60E0, 0x0FCD48, 0x0FCD56, 0x10D97E)
	FW( 672, 0x123280, 0x250730, 0x220DFC0, 0x2507F5, 0x250803, 0x20734E)
	FW( 700, 0x0BC730, 0x1170F0, 0x21C8EE0, 0x1171BE, 0x1171C6, 0x2CDD6E)
	FW( 750, 0x26F740, 0x1753E0, 0x21405B8, 0x1754AC, 0x1754B4, 0x0D2ED0)
	FW( 800, 0x430AE0, 0x01B3F0, 0x1B243E0, 0x01B4BC, 0x01B4C4, 0x155B50)
	FW( 850, 0x15D570, 0x2199A0, 0x1C64228, 0x219A6C, 0x219A74, 0x40BA10)
	FW( 900, 0x0B7A30, 0x37BE70, 0x2268D48, 0x37BF3C, 0x37BF44, 0x29A970)
	FW( 903, 0x0B79E0, 0x37A070, 0x2264D48, 0x37A13C, 0x37A144, 0x29A5F0)
	FW( 960, 0x205470, 0x1889D0, 0x2147830, 0x188A9C, 0x188AA4, 0x3323E0)
	FW(1000, 0x0C50F0, 0x33B040, 0x227BEF8, 0x33B10C, 0x33B114, 0x4812D0)
	FW(1050, 0x450E80, 0x428960, 0x22A9250, 0x428A2C, 0x428A34, 0x45DCC0)
	FW(1100, 0x2FCBD0, 0x245E10, 0x21FF130, 0x245EDC, 0x245EE4, 0x198650)
	FW(1102, 0x2FCBF0, 0x245E30, 0x21FF130, 0x245EFC, 0x245F04, 0x198670)
	FW(1150, 0x2E01A0, 0x4657A0, 0x22D1D50, 0x46586C, 0x465874, 0x3A2120)
	FW(1200, 0x2E03E0, 0x4659E0, 0x22D1D50, 0x465AAC, 0x465AB4, 0x3A2360)
	FW(1250, 0x2E0420, 0x465A20, 0x22D1D50, 0x465AEC, 0x465AF4, 0x3A23A0)
	FW(1300, 0x2E0440, 0x465A40, 0x22D1D50, 0x465B0C, 0x465B14, 0x3A23C0)
	FW(1302, 0x2E0450, 0x465A50, 0x22D1D50, 0x465B1C, 0x465B24, 0x3A23D0)
	FW(1350, 0x2E0460, 0x465E90, 0x22D1D50, 0x465F5C, 0x465F64, 0x3A2780)
	FW(1352, 0x2E0510, 0x466290, 0x22D1D50, 0x46635C, 0x466364, 0x3A2B90)
	default: return 0;
	}
}
#undef FW

#endif
