# 部署

本项目形态是「静态库 + 一次性命令行工具」，不是常驻服务，因此没有 systemd unit 或 Dockerfile——常驻服务需要网络监听，而网络编程投递前明确不做。这里的「部署」指：把二进制装到干净前缀，按三目录约定运行，并在该形态下复现崩溃恢复。

## 目录布局

- `<prefix>/bin/`：`kv_demo`、`kv_bench`（`cmake --install` 产出）
- `<prefix>/etc/`：配置目录（当前配置通过命令行参数传入，配置文件解析未做）
- `<prefix>/data/`：数据目录，放 `.wal` 日志文件
- `<prefix>/log/`：日志目录，stderr 重定向到 `kv.log`

## 部署步骤

```bash
# 1. 构建
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release

# 2. 安装到干净前缀
cmake --install build-release --prefix /tmp/kv

# 3. 准备三目录
mkdir -p /tmp/kv/etc /tmp/kv/data /tmp/kv/log

# 4. 运行：数据进 data 目录，日志进 log 目录
/tmp/kv/bin/kv_demo /tmp/kv/data/demo.wal put a 1 2> /tmp/kv/log/kv.log
/tmp/kv/bin/kv_demo /tmp/kv/data/demo.wal get a   # 输出 1

# 5. fsync 策略（配置外置）用 kv_bench 的第三参数演示
/tmp/kv/bin/kv_bench /tmp/kv/data/bench.wal 10000 nosync
```

## 崩溃恢复复现

```bash
/tmp/kv/bin/kv_demo /tmp/kv/data/demo.wal fill 1000000 &
sleep 1
kill -9 %1
/tmp/kv/bin/kv_demo /tmp/kv/data/demo.wal get k0   # 应输出 v0
```

重放成功说明：`kill -9` 后已确认写入的记录都能读回，尾部半条记录被截断，数据一致。

## 未做（诚实记录）

- 无 systemd unit / Dockerfile：无常驻服务，无网络。
- 配置仍是命令行参数，没有配置文件解析。
- 日志走 stderr 重定向，没有分级文件日志和轮转。
