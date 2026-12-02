#pragma once

#define set_bit(reg, bit) ((reg) |= (1 << (bit))) // coloca o bit em 1
#define clr_bit(reg, bit) ((reg) &= ~(1 << (bit))) // coloca o bit em 0
#define tst_bit(reg, bit) ((reg) & (1 << (bit))) // testa o estado do bit
#define cpl_bit(reg, bit) ((reg) ^= (1 << (bit))) // inverte o bit