# gpsp-kai-mod

`gpsp-kai-mod` 是 UO gpSP kai 的现代化维护仓库。项目目标是保留历史 PSP
版本的行为，同时逐步整理构建流程、目录结构和工程边界。

当前代码来源对应历史发布说明中的：

```text
UnOfficial gpSP kai 3.4 test 4 build 225
```

## 构建

构建环境固定为 PSPDEV Docker 镜像：

```sh
./scripts/build-docker.sh make clean
./scripts/build-docker.sh make
```

默认构建会生成：

- `build/`：所有中间产物，包括 PRX、EBOOT 相关对象文件和生成的 stub。
- `dist/`：可复制到 PSP 游戏目录的交付物。

`dist/` 中包含 `EBOOT.PBP`、PRX 模块、`cfg/`、`font/` 和
`game_config.txt`。运行时还需要合法来源的 `gba_bios.bin`，该文件不包含在仓库中，
也不应提交。

## 目录结构

```text
src/          主源码和 PSP 平台构建入口
include/      项目头文件
assets/       构建素材、运行时字体、历史资料归档
scripts/      构建和维护脚本
config/       构建配置和运行时配置源文件
tools/        历史工具和辅助工具
build/        本地构建中间产物，不进入 Git
dist/         本地交付包，不进入 Git
```

## 维护边界

- `src/` 和 `include/` 放置参与编译的源码和头文件。
- `config/runtime/` 和 `assets/runtime/` 是交付包的运行时输入。
- `assets/eboot/` 是 EBOOT 图像素材。
- `assets/archive/` 保存历史文档、发布说明和原始工具，默认不参与构建。
- `build/` 与 `dist/` 只能由构建流程生成。

更多协作规则见 `CONTRIBUTING.md`。
