# 编译器设置
CC = gcc
# 修改CFLAGS，添加-Wno-unused-parameter
CFLAGS = -Wall -Wextra -Wno-unused-parameter -g -Iinclude -Iproto_gen -Iproto_gen/google/protobuf -I/home/arnold/repos/zstd/lib
LDFLAGS = -lm -lprotobuf-c -lpthread -L/home/arnold/repos/zstd/lib -lzstd

# 添加 sanitizer 选项（调试用）
SANITIZER_FLAGS = -fsanitize=alignment -fsanitize=undefined
SANITIZER_LDFLAGS = -fsanitize=alignment -fsanitize=undefined

# 目标可执行文件
TARGET = main

# 源文件目录
SRC_DIR = src
MAIN_SRC = main.c
PROTO_GEN_DIR = proto_gen

# 自动查找源文件
SRCS = $(wildcard $(SRC_DIR)/*.c) $(MAIN_SRC) $(wildcard $(PROTO_GEN_DIR)/*.c) $(wildcard $(PROTO_GEN_DIR)/google/protobuf/*.c)

# 默认目标
all: $(TARGET)

# 添加 sanitizer 的调试目标
debug: CFLAGS += $(SANITIZER_FLAGS)
debug: LDFLAGS += $(SANITIZER_LDFLAGS)
debug: $(TARGET)

# 直接编译所有源文件生成可执行文件
$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# 清理生成的文件
clean:
	rm -f $(TARGET)

.PHONY: all clean debug