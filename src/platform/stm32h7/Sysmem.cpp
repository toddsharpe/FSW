/*
 * From STM32CubeIDE's generated sysmem.c. Copyright (c) 2022 STMicroelectronics. All rights reserved. This software
 * is licensed under terms that can be found in the LICENSE file in the root directory of this software component. If
 * no LICENSE file comes with this software, it is provided AS-IS.
 */

#include <errno.h>
#include <stdint.h>

static uint8_t *__sbrk_heap_end = NULL;

extern "C" void *_sbrk(ptrdiff_t incr)
{
  extern uint8_t _end;
  extern uint8_t _estack;
  extern uint32_t _Min_Stack_Size;
  const uint32_t stack_limit = (uint32_t)&_estack - (uint32_t)&_Min_Stack_Size;
  const uint8_t *max_heap = (uint8_t *)stack_limit;
  uint8_t *prev_heap_end;

  if (NULL == __sbrk_heap_end)
  {
    __sbrk_heap_end = &_end;
  }

  if (__sbrk_heap_end + incr > max_heap)
  {
    errno = ENOMEM;
    return (void *)-1;
  }

  prev_heap_end = __sbrk_heap_end;
  __sbrk_heap_end += incr;

  return (void *)prev_heap_end;
}
