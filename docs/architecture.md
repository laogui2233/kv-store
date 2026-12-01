# 架构

## 依赖方向

```
KVStore
  ├── Storage（接口）  ← FileStorage
  ├── Index（接口）    ← InMemoryIndex
  └── Codec（接口）    ← 待抽：WalCodec
```

`KVStore` 只依赖抽象，不碰 `open` / `write` / `fsync` / `unordered_map`。换存储后端或换编码不影响上层。

## 写路径

1. 校验 key 非空。
2. 编码成记录字节（含 CRC32）。
3. `Storage::Append` 追加写并 `fsync`。
4. 成功后才更新 `Index`。

顺序不能反：先改内存再写盘，崩溃后会出现「内存里有、盘上没有」的数据。

## 读路径

只查 `Index`，不碰磁盘。

## 启动路径

1. `Storage::Open` 打开文件。
2. `Storage::ReadAll` 读出全部字节。
3. 逐条解码：完整则应用到 `Index`；不完整则停止；CRC 不符返回 `Corruption`。
4. 尾部有残留时 `Storage::Truncate` 截掉。

## 边界与取舍

- 崩溃点：`write` 之后、`fsync` 之前进程被杀，这条记录可能丢，但不会写坏前面的记录。
- 损坏与不完整分开处理：不完整是崩溃的正常形态，截断；CRC 不符是数据被破坏，拒绝启动。
- 单线程：索引没有锁，当前不做并发访问。

## 已知限制

- 索引全内存，容量受内存限制。
- WAL 只追加不回收，长时间运行文件持续增长。
- 无并发控制。
