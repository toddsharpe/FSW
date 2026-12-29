#pragma once

#define __SCB_DCACHE_LINE_SIZE  32U

#define DMA_ALIGN __attribute__ ((aligned (__SCB_DCACHE_LINE_SIZE)))

#define __ASM                                  __asm

#define __STATIC_FORCEINLINE                   __attribute__((always_inline)) static inline

__STATIC_FORCEINLINE void __DMB(void)
{
  __ASM volatile ("dmb 0xF":::"memory");
}

__STATIC_FORCEINLINE void __DSB(void)
{
  __ASM volatile ("dsb 0xF":::"memory");
}

__STATIC_FORCEINLINE void __ISB(void)
{
  __ASM volatile ("isb 0xF":::"memory");
}
