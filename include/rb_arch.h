#ifndef RB_ARCH_H
#define RB_ARCH_H

#if defined(__GNUC__) || defined(__clang__)
#define RB_COMPILER_BARRIER() __asm__ __volatile__("" ::: "memory")

static inline void rb_smp_mb(void)
{
#if defined(__x86_64__) || defined(__i386__)
    __asm__ __volatile__("mfence" ::: "memory");
#elif defined(__aarch64__)
    __asm__ __volatile__("dmb ish" ::: "memory");
#elif defined(__arm__)
    __asm__ __volatile__("dmb ish" ::: "memory");
#elif defined(__riscv)
    __asm__ __volatile__("fence rw, rw" ::: "memory");
#elif defined(__powerpc__) || defined(__ppc__) || defined(__PPC__)
    __asm__ __volatile__("sync" ::: "memory");
#else
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

static inline void rb_smp_rmb(void)
{
#if defined(__x86_64__) || defined(__i386__)
    RB_COMPILER_BARRIER();
#elif defined(__aarch64__)
    __asm__ __volatile__("dmb ishld" ::: "memory");
#elif defined(__arm__)
    __asm__ __volatile__("dmb ish" ::: "memory");
#elif defined(__riscv)
    __asm__ __volatile__("fence r, r" ::: "memory");
#elif defined(__powerpc__) || defined(__ppc__) || defined(__PPC__)
    __asm__ __volatile__("lwsync" ::: "memory");
#else
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
#endif
}

static inline void rb_smp_wmb(void)
{
#if defined(__x86_64__) || defined(__i386__)
    RB_COMPILER_BARRIER();
#elif defined(__aarch64__)
    __asm__ __volatile__("dmb ishst" ::: "memory");
#elif defined(__arm__)
    __asm__ __volatile__("dmb ishst" ::: "memory");
#elif defined(__riscv)
    __asm__ __volatile__("fence w, w" ::: "memory");
#elif defined(__powerpc__) || defined(__ppc__) || defined(__PPC__)
    __asm__ __volatile__("lwsync" ::: "memory");
#else
    __atomic_thread_fence(__ATOMIC_RELEASE);
#endif
}

#else
#include <stdatomic.h>
#define RB_COMPILER_BARRIER() atomic_signal_fence(memory_order_seq_cst)
static inline void rb_smp_mb(void) { atomic_thread_fence(memory_order_seq_cst); }
static inline void rb_smp_rmb(void) { atomic_thread_fence(memory_order_acquire); }
static inline void rb_smp_wmb(void) { atomic_thread_fence(memory_order_release); }
#endif

#endif
