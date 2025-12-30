# Makefile for SF Shell User Guide
# 编译 SF Shell 用户指南 PDF

TEXFILE = main.tex
PDFFILE = main.pdf
LATEX = xelatex
BIBTEX = bibtex

# 检查是否安装了 xelatex
XELATEX := $(shell which xelatex 2>/dev/null)
ifeq ($(XELATEX),)
    $(error xelatex not found. Please install texlive-xetex package)
endif

.PHONY: all clean pdf view

all: pdf

pdf: $(PDFFILE)

$(PDFFILE): $(TEXFILE) chapters/*.tex
	@echo "编译 SF Shell 用户指南..."
	$(LATEX) -interaction=nonstopmode $(TEXFILE)
	$(LATEX) -interaction=nonstopmode $(TEXFILE)
	@echo "编译完成: $(PDFFILE)"

view: $(PDFFILE)
	@if command -v evince >/dev/null 2>&1; then \
		evince $(PDFFILE) & \
	elif command -v okular >/dev/null 2>&1; then \
		okular $(PDFFILE) & \
	elif command -v xdg-open >/dev/null 2>&1; then \
		xdg-open $(PDFFILE) & \
	else \
		echo "未找到 PDF 查看器，请手动打开 $(PDFFILE)" \
	fi

clean:
	@echo "清理临时文件..."
	rm -f *.aux *.log *.out *.toc *.bbl *.blg *.nav *.snm *.vrb *.fls *.fdb_latexmk *.synctex.gz
	@echo "清理完成"

distclean: clean
	rm -f $(PDFFILE)

help:
	@echo "可用目标:"
	@echo "  all      - 编译 PDF（默认）"
	@echo "  pdf      - 编译 PDF"
	@echo "  view     - 编译并查看 PDF"
	@echo "  clean    - 清理临时文件"
	@echo "  distclean - 清理所有生成的文件"
	@echo "  help     - 显示此帮助信息"

