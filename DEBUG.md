# ebts 调试指南

## 编译和运行

### 基本编译
```bash
make
```

### 调试版本编译
```bash
make debug
```

### 运行程序
```bash
make run
# 或者直接运行
./ebts
```

### 清理编译文件
```bash
make clean
```

## 调试方法

### 1. 使用 GDB 调试
```bash
# 编译调试版本
make debug

# 启动 GDB
gdb ./ebts

# GDB 常用命令
(gdb) run                    # 运行程序
(gdb) break main             # 在 main 函数设置断点
(gdb) break shell.c:45       # 在指定文件行号设置断点
(gdb) continue               # 继续执行
(gdb) step                   # 单步执行
(gdb) next                   # 下一行
(gdb) print variable_name    # 打印变量值
(gdb) backtrace             # 查看调用栈
(gdb) quit                  # 退出 GDB
```

### 2. 使用 Valgrind 检查内存
```bash
# 安装 valgrind (如果没有)
brew install valgrind  # macOS
# 或 sudo apt-get install valgrind  # Linux

# 检查内存泄漏
valgrind --leak-check=full ./ebts
```

### 3. 添加调试输出
在代码中添加调试信息：
```c
#ifdef DEBUG
    printf("DEBUG: 变量值 = %d\n", variable);
#endif
```

### 4. 常见问题排查
- 段错误：使用 GDB 查看崩溃位置
- 内存泄漏：使用 Valgrind 检查
- 编译错误：检查头文件包含和函数声明