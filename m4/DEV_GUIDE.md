# MAX78000 工程配置指南

本文档描述如何在新工程目录中配置编译、烧录和调试环境。

---

## 工具链路径

所有路径基于本机环境 (`D:/develop/MCU/ADI/`):

| 工具 | 路径 |
|------|------|
| MSDK | `D:/develop/MCU/ADI/SDK/MAX` |
| GCC | `D:/develop/MCU/ADI/Tools/gcc/arm-none-eabi/bin/arm-none-eabi` |
| OpenOCD | `D:/develop/MCU/ADI/Tools/openocd` |
| make | `D:/develop/MCU/ADI/make.exe` |
| GDB | `D:/develop/MCU/ADI/Tools/gcc/arm-none-eabi/bin/arm-none-eabi-gdb.exe` |

---

## 编译

### 命令行编译

```bash
make -C <project_dir> -f Makefile TARGET=MAX78000 BOARD=FTHR_RevA PROJECT=m4 MAXIM_PATH=D:/develop/MCU/ADI/SDK/MAX PREFIX=D:/develop/MCU/ADI/Tools/gcc/arm-none-eabi/bin/arm-none-eabi
```

### 参数说明

| 参数 | 值 | 说明 |
|------|-----|------|
| `TARGET` | MAX78000 | 芯片型号 |
| `BOARD` | FTHR_RevA | 板级支持包 |
| `PROJECT` | m4 | 输出文件名 (m4.elf) |
| `MAXIM_PATH` | D:/develop/MCU/ADI/SDK/MAX | MSDK 根目录 |
| `PREFIX` | arm-none-eabi- | GCC 工具链前缀 |

### VSCode Tasks 配置 (tasks.json)

```json
{
  "label": "build",
  "type": "shell",
  "command": "D:/develop/MCU/ADI/make.exe -C ${workspaceFolder} -f Makefile TARGET=MAX78000 BOARD=FTHR_RevA PROJECT=m4 MAXIM_PATH=D:/develop/MCU/ADI/SDK/MAX PREFIX=D:/develop/MCU/ADI/Tools/gcc/arm-none-eabi/bin/arm-none-eabi",
  "group": "build",
  "problemMatcher": []
}
```

---

## 烧录

### OpenOCD + CMSIS-DAP

**烧录并运行**:
```bash
openocd.exe -s D:/develop/MCU/ADI/Tools/openocd/share/openocd/scripts \
  -f interface/cmsis-dap.cfg -f target/max78000.cfg \
  -c "program <elf_path> verify reset run exit"
```

**Flash 地址**: `0x10000000`

### 常用烧录命令

```json
{
  "label": "flash & run (OpenOCD)",
  "type": "shell",
  "command": "D:/develop/MCU/ADI/Tools/openocd/bin/openocd.exe -s D:/develop/MCU/ADI/Tools/openocd/share/openocd/scripts -f interface/cmsis-dap.cfg -f target/max78000.cfg -c \"program <elf_path> verify reset run exit\"",
  "group": "build",
  "problemMatcher": [],
  "dependsOn": ["build"]
}
```

---

## 调试

### VSCode Launch 配置 (launch.json)

```json
{
  "configurations": [
    {
      "name": "CFS: Debug with GDB and OpenOCD (ARM Embedded)",
      "executable": "${workspaceFolder}/build/m4.elf",
      "cwd": "${workspaceFolder}/build",
      "request": "launch",
      "type": "cortex-debug",
      "runToEntryPoint": "main",
      "servertype": "openocd",
      "serverpath": "D:/develop/MCU/ADI/Tools/openocd/bin/openocd.exe",
      "windows": {
        "gdbPath": "D:/develop/MCU/ADI/Tools/gcc/arm-none-eabi/bin/arm-none-eabi-gdb.exe"
      },
      "svdPath": "D:/develop/MCU/ADI/SDK/MAX/Libraries/CMSIS/Device/Maxim/MAX78000/Include/max78000.svd",
      "searchDir": [
        "D:/develop/MCU/ADI/Tools/openocd/share/openocd/scripts"
      ],
      "configFiles": [
        "interface/cmsis-dap.cfg",
        "target/max78000.cfg"
      ],
      "gdbTarget": "localhost:3333",
      "preLaunchCommands": [
        "set logging overwrite on",
        "set logging file debug-arm.log",
        "set logging on",
        "tbreak abort",
        "tbreak _exit",
        "set remotetimeout 60"
      ],
      "preLaunchTask": "build"
    }
  ]
}
```

### 关键配置项

| 字段 | 值 | 说明 |
|------|-----|------|
| `executable` | `${workspaceFolder}/build/m4.elf` | 编译产物路径 |
| `servertype` | openocd | 调试服务器类型 |
| `serverpath` | openocd.exe 路径 | OpenOCD 可执行文件 |
| `gdbPath` | arm-none-eabi-gdb.exe 路径 | GDB 调试器 |
| `svdPath` | max78000.svd 路径 | 外设寄存器视图定义 |
| `searchDir` | OpenOCD scripts 目录 | 搜索配置文件 |
| `configFiles` | CMSIS-DAP + MAX78000 配置 | 调试接口和目标芯片 |
| `gdbTarget` | localhost:3333 | GDB 连接地址 |
| `preLaunchTask` | build | 调试前自动编译 |

---

## 移植到新工程

### 需要复制的文件

```
m4/.vscode/launch.json      → 修改 paths (可使用 ${workspaceFolder} 变量)
m4/.vscode/tasks.json       → 修改 paths
m4/.vscode/cfs.tasks.json   → 修改 paths
m4/.vscode/flash_openocd.json
m4/Makefile                 (MSDK 标准模板，通常无需修改)
m4/project.mk               → 根据项目需求调整
m4/config.mk                → 根据需要的库调整
m4/memory.ld                → 根据芯片型号可能需要调整
m4/soc_init.c/h             → 根据外设配置重新生成
```

### 修改注意事项

1. **路径变量**: 使用 `${workspaceFolder}` 替代绝对路径，便于移植
2. **SVD 文件**: 不同芯片使用不同的 .svd 文件
3. **target cfg**: 更换为对应芯片的 OpenOCD target 配置文件
4. **BOARD**: 根据实际使用的板卡选择 (如 FTHR_RevA, EvKit_V1 等)
5. **PROJECT**: 设置为实际的项目名

---

## 目录结构示例

```
<project_dir>/
├── .vscode/
│   ├── launch.json
│   ├── tasks.json
│   ├── cfs.tasks.json
│   ├── flash_openocd.json
│   └── settings.json
├── src/
│   └── main.c
├── build/                   (编译输出目录)
│   └── m4.elf
├── Makefile                 (MSDK 标准)
├── project.mk               (项目配置)
├── config.mk                (库依赖)
├── memory.ld                (链接脚本)
└── soc_init.c/h             (引脚初始化)
```

---

## 快速开始

1. 复制上述文件到新工程目录
2. 修改 `.vscode/*.json` 中的路径为新项目路径
3. 根据芯片型号修改 `target/max78000.cfg` (如需)
4. 修改 `project.mk` 中的项目名和配置
5. 执行 `make` 编译
6. 使用 VSCode Launch 配置开始调试
