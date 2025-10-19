# proto-mcap 静态库

## 项目简介

`proto-mcap` 提供了一套纯 C 的 MCAP 写入器实现，搭配 `protobuf-c`
消息生成器，可在嵌入式环境中高效地将传感器/业务数据写入
MCAP 文件。本目录现在通过 CMake 构建为一个可复用的静态库，供
上层应用或其他组件链接使用。

## 目录结构

- `include/`：对外公开的头文件（`McapWriter`、`FileWriter`、`Schema` 等）。
- `src/`：核心实现，包括 `McapWriter`、CRC/缓冲区工具等。
- `proto/`：`.proto` 定义（用于生成 `protobuf-c` 代码）。
- `proto_gen/`：已生成的 `protobuf-c` 源码与头文件。
- `main.c`：简单的本地调试示例（不会被 CMake 构建）。

## 构建与安装

### 在顶层工程中使用

顶层 `CMakeLists.txt` 已经加入 `add_subdirectory(external/proto-mcap)`，
因此执行项目现有的 `./build.sh app` 或 `./build.sh test` 时会自动编译
出 `libproto-mcap.a`。

### 单独构建本库

在交叉工具链环境已配置好的前提下，可以单独构建本目录：

```bash
cd external/proto-mcap
cmake -B build
cmake --build build --target proto_mcap
```

生成的静态库位于 `build/`（或顶层的 `out/lib`）目录下，对应 CMake
目标名为 `proto-mcap::proto_mcap`。

## 与其它工程集成

在需要使用 MCAP 写入能力的目标中加入：

```cmake
target_link_libraries(my_target
    PRIVATE
        proto-mcap::proto_mcap
        protobuf-c            # 静态库只声明依赖，最终链接时仍需提供
)
```

静态库内部默认使用 `zstd` 进行块压缩，交叉工具链已经提供该库，
因此不再在 CMake 中显式链接 `-lzstd`。如果您的工具链未内置
`zstd`，需要在最终可执行文件中自行链接。

## 核心接口速览

### McapWriter 工作流程

1. `McapWriter_Create()` / `McapWriter_Destroy()`：创建和释放写入器。  
2. `McapWriter_Open(writer, path, chunk_size)`：打开文件并写入 MCAP 头部。  
3. `Schema_*`：定义消息的编码和元信息，`McapWriter_AddSchema()` 注册。  
4. `Channel_*`：设置通道名、编码与 schema 绑定，`McapWriter_AddChannel()` 注册。  
5. `Message_*`：填充 `channelId`、时间戳、负载数据等，调用 `McapWriter_WriteMessage()` 写入。  
6. `McapWriter_Close()`：写入统计信息、索引与结尾，刷新并关闭文件。

### Schema / Channel / Message

- `Schema_Create()`：初始化结构体并提供 `Schema_SetName/Encoding/Data()`
  修改字段。
- `Channel_Create(topic, encoding, schemaId)`：指定通道名及消息编码。
- `Message_Create()`：分配消息缓存，写入 `channelId`、
  `logTime`/`publishTime`、`data` 指针和大小后交给写入器处理。

### 辅助组件

- `FileWriter_*`：对 `FILE*` 的封装，内置 CRC 计算与缓冲写出。
- `ZStdWriter_*`：对 ZSTD 压缩上下文的封装，负责 chunk 压缩、CRC。
- `Statistics_*`：统计通道消息数、chunk 数等信息，最终写入摘要区。
- `ChunkIndex_*` / `MessageIndex_*`：生成摘要索引，支持快速回溯。

## Protobuf 消息生成

库默认将生成文件放在 `proto_gen/`。若新增 `.proto` 文件，可使用
`protoc-c` 重新生成：

```bash
protoc-c \
  --c_out=proto_gen \
  --proto_path=proto \
  proto/*.proto
```

随后重新运行 CMake 构建即可。现有的 `Point2.pb-c.[ch]` 提供最简单的
消息示例，可在 `main.c` 中查看序列化与反序列化流程。

## 简单示例

```c
#include "mcap_writer.h"
#include "file_writer.h"
#include "status.h"
#include "Point2.pb-c.h"
#include <stdlib.h>

void write_point(const char *path) {
    McapWriter *writer = McapWriter_Create();

    if (!Status_ok(McapWriter_Open(writer, path, 1024 * 1024))) {
        /* 处理错误 */
        return;
    }

    Schema *schema = Schema_Create();
    Schema_SetName(schema, "example.Point2");
    Schema_SetEncoding(schema, "protobuf");
    Schema_SetData(schema, "foxglove.Point2");
    McapWriter_AddSchema(writer, schema);

    Channel *channel = Channel_Create("/point", "protobuf", schema->id);
    McapWriter_AddChannel(writer, channel);

    Foxglove__Point2 point = FOXGLOVE__POINT2__INIT;
    point.x = 1.0;
    point.y = 2.0;

    size_t size = foxglove__point2__get_packed_size(&point);
    uint8_t *buffer = malloc(size);
    foxglove__point2__pack(&point, buffer);

    Message *msg = Message_Create();
    msg->channelId = channel->id;
    msg->logTime = msg->publishTime = 0;
    msg->data = buffer;
    msg->dataSize = size;

    McapWriter_WriteMessage(writer, msg);
    McapWriter_Close(writer);

    Message_Destroy(msg);
    free(buffer);
    Channel_Destroy(channel);
    Schema_Destroy(schema);
    McapWriter_Destroy(writer);
}
```

## 注意事项

- 静态库不负责链接外部依赖，最终可执行文件需确保可用的
  `protobuf-c`（以及视环境而定的 `zstd`）。
- `main.c` 仅用于本地调试，如需示例请参考并根据自身平台调整
  内存分配策略。
- 若在交叉编译环境下使用，请确认工具链 `sysroot` 已包含所需头文件。

如需进一步扩展或遇到问题，可在 README 中补充更多测试与调试步骤。
