# simple_ufifo

`simple_ufifo` 是一个用户态 C 语言 ring buffer 实现，语义上参考 Linux 内核 `kfifo` 的基础字节 FIFO 子集。

项目目标：

- 提供单生产者、单消费者（SPSC）无锁 FIFO。
- 在多消费者或多生产者场景下，通过外部锁组合使用。
- 使用 2 的幂容量、单调递增 `in/out` 索引和 `mask` 回绕。
- 封装 x86、ARM/AArch64、RISC-V、PowerPC 等体系结构的内存屏障。

## 构建与测试

```sh
make test
```

构建示例：

```sh
make examples
./build/spsc_example
./build/spmc_example
./build/mpmc_example
```

在 Windows Git Bash、MSYS2、MinGW 或提供 `make`/`cc`/`pthread` 的环境中使用。

## 目录结构

- `include/ringbuffer.h`：公开 API。
- `include/rb_arch.h`：体系结构屏障封装。
- `src/ringbuffer.c`：核心实现。
- `tests/`：基础测试和多线程正确性测试。
- `examples/`：SPSC、SPMC、MPMC 使用示例。
- `docs/ringbuffer.md`：完整设计说明与 Linux 4.19.90 `kfifo` 语义对比。

## 并发语义

SPSC 场景可以直接使用 `rb_in` 和 `rb_out`。SPMC 需要锁住消费者侧，MPMC 需要分别锁住生产者侧和消费者侧。详细说明见 [docs/ringbuffer.md](docs/ringbuffer.md)。
