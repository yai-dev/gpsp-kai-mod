# Contributing

本仓库优先保证 PSPDEV Docker 构建可重复。结构调整、源码修改和文档更新都应以可验证为准。

## 基本流程

提交前至少运行：

```sh
./scripts/build-docker.sh make clean
./scripts/build-docker.sh make
git diff --check
```

构建会递增 `VERSION` 中的 `BUILD_COUNT`。验证构建后，如果本次改动不需要记录新的构建号，
应在提交前恢复该文件。

## 目录约定

- `src/`：`.c`、`.S` 等源码文件，以及 PSP 平台构建入口。
- `include/`：项目头文件。
- `config/`：构建配置和运行时配置源文件。
- `assets/`：运行时字体、EBOOT 图像素材和历史归档。
- `scripts/`：可重复使用的维护脚本。
- `tools/`：历史工具和辅助工具。
- `build/`：构建中间产物，不提交。
- `dist/`：交付包，不提交。

## 变更原则

- 不把生成文件提交到源码目录。
- 不提交 BIOS、ROM、存档、调试日志或本地 IDE 元数据。
- 移动文件后同步 Makefile、文档和验证命令。
- 警告清理与行为变更分开提交。
- 历史资料默认迁入 `assets/archive/`，删除前需要先确认来源和用途。
