#ifndef _BCM_PREFETCH_H
#define _BCM_PREFETCH_H

/* 32-bit ARM (ARMv7): pld; 64-bit ARM (ARMv8): prfm. Keyed on the kernel arch, not per chip. */
#if defined(CONFIG_ARM)
static inline void _bcm_prefetch(const void * addr)
{
	__asm__ __volatile__("pld\t%a0" : : "p"(addr) : "cc");
}
static inline void bcm_prefetch_ld(const void * addr) { _bcm_prefetch(addr); }
static inline void bcm_prefetch_st(const void * addr) { _bcm_prefetch(addr); }
static inline void bcm_prefetch(const void * addr)    { _bcm_prefetch(addr); }
static inline void bcm_prefetch_multiple(const void * addr, const int cachelines)
{
	switch (cachelines) {
	default:
	case 4:
		__asm__ __volatile__("pld\t%a0" : : "p"(addr + (L1_CACHE_BYTES * 3)) : "cc");
		fallthrough;
	case 3:
		__asm__ __volatile__("pld\t%a0" : : "p"(addr + (L1_CACHE_BYTES * 2)) : "cc");
		fallthrough;
	case 2:
		__asm__ __volatile__("pld\t%a0" : : "p"(addr + (L1_CACHE_BYTES * 1)) : "cc");
		fallthrough;
	case 1:
		__asm__ __volatile__("pld\t%a0" : : "p"(addr + (L1_CACHE_BYTES * 0)) : "cc");
	}
	return;
}
#elif defined(CONFIG_ARM64)
static inline void bcm_prefetch_ld(const void * addr)
{
	__asm__ __volatile__("prfm pldl1keep, %a0" : : "p"(addr) : "cc");
}
static inline void bcm_prefetch_st(const void * addr)
{
	__asm__ __volatile__("prfm pstl1keep, %a0" : : "p"(addr) : "cc");
}
static inline void bcm_prefetch(const void * addr) { bcm_prefetch_ld(addr); }
static inline void bcm_prefetch_multiple(const void * addr, const int cachelines)
{
	switch (cachelines) {
	default:
	case 4:
		__asm__ __volatile__("prfm pldl1keep, %a0" : : "p"(addr + (L1_CACHE_BYTES * 3)) : "cc");
		fallthrough;
	case 3:
		__asm__ __volatile__("prfm pldl1keep, %a0" : : "p"(addr + (L1_CACHE_BYTES * 2)) : "cc");
		fallthrough;
	case 2:
		__asm__ __volatile__("prfm pldl1keep, %a0" : : "p"(addr + (L1_CACHE_BYTES * 1)) : "cc");
		fallthrough;
	case 1:
		__asm__ __volatile__("prfm pldl1keep, %a0" : : "p"(addr + (L1_CACHE_BYTES * 0)) : "cc");
	}
	return;
}

#else
static inline void bcm_prefetch_ld(const void * addr) { }
static inline void bcm_prefetch_st(const void * addr) { }
static inline void bcm_prefetch(const void * addr) { }
static inline void bcm_prefetch_multiple(const void * addr, const int cachelines) { }
#endif
#endif /* _BCM_PREFETCH_H */
