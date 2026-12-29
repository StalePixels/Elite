// The stack is at the top of main memory, below the banks at 0xC000.
#pragma output REGISTER_SP = 0xBFE0
#pragma output CLIB_MALLOC_HEAP_SIZE = 0
#pragma output CLIB_STDIO_HEAP_SIZE = 0
#pragma output CLIB_EXIT_STACK_SIZE = 1
// The address of a bank's code is where sp_far16 maps it, without the number of
// its page above it: then z80asm can take the high byte of an address.
#pragma define CRT_ORG_BANK_16=0xC000
