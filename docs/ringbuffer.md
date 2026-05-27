# C Ringbuffer 说明

## 目标

本实现提供一个类似 Linux 内核 `kfifo` 的字节环形缓冲区。核心数据结构使用 2 的幂容量、单调递增的 `in/out` 索引和 `mask` 完成回绕。默认并发模型是单生产者、单消费者（SPSC）无锁访问。

## 与 Linux 4.19.90 kfifo 的语义对比

Linux 4.19.90 的 `kfifo` 主要语义包括：

- FIFO 容量必须按 2 的幂处理，使用 `mask` 做索引回绕。
- `in` 表示写入位置，`out` 表示读取位置，长度为 `in - out`。
- 单个写者与单个读者并发时可以不加锁。
- 多个写者需要保护写入侧，多个读者需要保护读取侧。
- 提供 `in/out/peek/skip/reset/len/avail/is_empty/is_full` 等基础操作。
- 还支持内核专用能力：record FIFO、DMA scatterlist、`copy_to_user/copy_from_user`、自旋锁辅助宏、静态声明宏、类型化元素 FIFO 等。

当前实现覆盖了基础字节 FIFO、SPSC 无锁语义、查询接口、peek、skip、reset，以及外部 buffer 初始化和内部分配初始化。当前没有覆盖 record FIFO、DMA、用户态拷贝、内核锁宏、类型化宏接口和 scatterlist 相关语义。

因此，它不是 Linux `kfifo` 的完整移植，而是覆盖了 `__kfifo_in/__kfifo_out` 一类基础字节流 FIFO 的用户态子集。

## 多体系结构支持

`include/rb_arch.h` 封装了架构相关屏障：

- x86/x86_64：写屏障和读屏障使用编译器屏障，完整屏障使用 `mfence`。
- ARM/AArch64：使用 `dmb ish`、`dmb ishld`、`dmb ishst`。
- RISC-V：使用 `fence`。
- PowerPC：使用 `sync` 或 `lwsync`。
- 未识别架构：回退到 C11/GCC 原子 fence。

公开 API 同时使用 C11 `_Atomic` 与 acquire/release 语义，保证生产者发布数据后消费者再读取数据内容。

## API 简表

- `rb_init(&rb, buffer, size)`：使用调用者提供的 buffer，`size` 必须是 2 的幂。
- `rb_alloc(&rb, size)`：内部分配 buffer，之后用 `rb_free` 释放。
- `rb_in(&rb, src, len)`：写入最多 `len` 字节，返回实际写入字节数。
- `rb_out(&rb, dst, len)`：读出并移除最多 `len` 字节。
- `rb_peek(&rb, dst, len)`：读出但不移除。
- `rb_skip(&rb, len)`：丢弃最多 `len` 字节。
- `rb_len(&rb)` / `rb_avail(&rb)`：查询已用和可用空间。
- `rb_is_empty(&rb)` / `rb_is_full(&rb)`：查询空满状态。
- `rb_reset(&rb)`：清空 FIFO，仅应在无并发访问时使用。

## 并发使用规则

SPSC 场景可直接调用 `rb_in` 和 `rb_out`。这是当前实现的无锁目标场景。

SPMC 场景只有一个生产者，但多个消费者会竞争 `out`，必须在所有消费者的 `rb_out/rb_peek/rb_skip` 外层加同一把锁。

MPMC 场景多个生产者会竞争 `in`，多个消费者会竞争 `out`，因此写入侧和读取侧都要加锁。示例中使用两把 `pthread_mutex_t`，分别保护生产者侧和消费者侧。

## 构建与测试

```sh
make test
```

该命令会运行基础单线程测试和多线程正确性测试。多线程测试验证 SPSC、SPMC、MPMC 三种用法中，每个序号恰好被消费一次。

构建示例：

```sh
make examples
./build/spsc_example
./build/spmc_example
./build/mpmc_example
```

## 文件结构

- `include/ringbuffer.h`：公开 API 和数据结构。
- `include/rb_arch.h`：体系结构屏障封装。
- `src/ringbuffer.c`：核心实现。
- `tests/test_ringbuffer.c`：基础功能测试。
- `tests/test_ringbuffer_threads.c`：多线程正确性测试。
- `examples/`：SPSC、SPMC、MPMC 示例。
