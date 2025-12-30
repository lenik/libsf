# SF 文档编译说明

本目录包含 SF 库和 SF Shell 的中文 LaTeX 文档。

## 目录结构

```
docs/
├── Makefile              # 顶层 Makefile，编译所有文档
├── libsf/                # SF 库参考手册
│   ├── Makefile
│   ├── main.tex
│   └── chapters/         # 章节文件
└── sf-cmd/               # SF Shell 用户指南
    ├── Makefile
    ├── main.tex
    └── chapters/         # 章节文件
```

## 前置要求

编译这些文档需要安装以下软件包：

### Debian/Ubuntu

```bash
sudo apt-get install texlive-xetex texlive-lang-chinese texlive-latex-extra
```

### 其他 Linux 发行版

请根据您的发行版安装相应的 TeX Live 包，确保包含：
- `xelatex`（XeLaTeX 编译器）
- 中文字体支持
- `ctex` 宏包

## 使用方法

### 编译所有文档

在 `docs/` 目录下运行：

```bash
make
```

这将编译 `libsf` 和 `sf-cmd` 两个文档。

### 编译单个文档

#### 编译 SF 库参考手册

```bash
cd libsf
make
```

或从 `docs/` 目录：

```bash
make libsf
```

#### 编译 SF Shell 用户指南

```bash
cd sf-cmd
make
```

或从 `docs/` 目录：

```bash
make sf-cmd
```

### 查看 PDF

编译完成后，可以使用 `view` 目标自动打开 PDF：

```bash
cd libsf
make view
```

或手动打开生成的 PDF 文件：
- `libsf/main.pdf` - SF 库参考手册
- `sf-cmd/main.pdf` - SF Shell 用户指南

### 清理临时文件

清理编译过程中生成的临时文件：

```bash
make clean
```

清理所有生成的文件（包括 PDF）：

```bash
cd libsf
make distclean
```

### 获取帮助

查看可用的 Makefile 目标：

```bash
cd libsf
make help
```

## Makefile 目标说明

### 顶层 Makefile (`docs/Makefile`)

- `all` - 编译所有文档（默认）
- `libsf` - 编译 SF 库参考手册
- `sf-cmd` - 编译 SF Shell 用户指南
- `clean` - 清理所有临时文件

### 子目录 Makefile (`libsf/Makefile`, `sf-cmd/Makefile`)

- `all` 或 `pdf` - 编译 PDF（默认）
- `view` - 编译并自动打开 PDF
- `clean` - 清理临时文件（.aux, .log, .toc 等）
- `distclean` - 清理所有生成的文件（包括 PDF）
- `help` - 显示帮助信息

## 故障排除

### xelatex 未找到

如果出现 "xelatex not found" 错误，请安装 TeX Live：

```bash
sudo apt-get install texlive-xetex
```

### 中文字体问题

如果编译时出现字体警告，可能需要安装中文字体：

```bash
sudo apt-get install fonts-wqy-zenhei fonts-wqy-microhei
```

### 编译错误

如果编译失败，请检查：

1. 所有章节文件是否存在
2. LaTeX 包是否完整安装
3. 查看 `.log` 文件了解详细错误信息

## 注意事项

- PDF 需要编译两次才能正确生成目录和交叉引用
- 编译过程可能较慢，请耐心等待
- 生成的 PDF 文件较大，因为包含中文字体嵌入

