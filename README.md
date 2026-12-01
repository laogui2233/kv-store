# KV 存储引擎

单机持久化 key-value 存储引擎。学习项目，用来把 C++ 工程能力落到可验证的代码上。

## 做什么

- 内存索引 + 追加写 WAL，支持 `Put` / `Get` / `Delete`，key 与 value 二进制安全。
- 每条写操作先追加到日志并 `fsync`，成功后才改内存表。
- 启动时重放日志恢复数据；尾部不完整记录会被截断；CRC32 校验失败返回 `Corruption`。
- 分层：`KVStore` 只依赖 `Storage`（文件读写）、`Index`（内存索引）、`Codec`（编解码）三个接口。

## 怎么跑

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

命令行入口，`demo.wal` 是日志文件路径：

```bash
./build/kv_demo demo.wal put name kv
./build/kv_demo demo.wal get name
./build/kv_demo demo.wal del name
./build/kv_demo demo.wal fill 1000
```

## 证明了什么

- 崩溃恢复：`fill` 过程中 `kill -9`，重启后重放成功，已确认写入的 key 能读回。
- 记录格式：类型 1 字节 + key 长度 4 字节小端 + key + value 长度 4 字节 + value + CRC32 4 字节。
- 不完整尾部：重放停止并 `ftruncate` 截断，后续追加不会接在坏记录后面。
- 损坏检测：任意字节被改，CRC 不符，打开返回 `Corruption`，不会静默读出脏数据。
- 测试：`ctest` 一条命令，13 条用例覆盖往返、覆盖写、缺失 key、空 key、重放、截断、损坏、二进制安全、空值、大值、幂等关闭。

## 性能

环境：WSL2（Ubuntu），g++ 15.2，Debug 构建，仓库在 `/mnt/c`（Windows 盘挂载，`fsync` 比原生 ext4 慢）。

```bash
./build/kv_bench bench.wal 10000
```

- `put ops/sec ≈ 700–900`：每次写都 `fsync`，受磁盘落盘限制，这是「崩溃后不丢已确认数据」的代价。同一台机器多次运行有波动。
- `put ops/sec（nosync）≈ 3900`：关掉每写 `fsync` 后约 4 倍；代价是崩溃时最近几条记录可能丢失。复现：`./build/kv_bench bench.wal 10000 nosync`。
- `get ops/sec ≈ 220–240 万`：只查内存索引，不碰磁盘。
- `get p99 ≈ 0.6 µs`。

数字会随机器和文件系统变化，复现命令见上面代码块。

## 已知限制

- 索引全内存，容量受内存限制。
- WAL 只追加不回收，长时间运行文件持续增长，没有 compaction。
- 单线程，无并发控制。
