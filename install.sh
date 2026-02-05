#!/bin/bash

# Git Tag Manager 安装脚本
# 将 git-tag-manager 添加到 PATH

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
BINARY="$BUILD_DIR/git-tag-manager"
INSTALL_DIR="$HOME/.local/bin"

echo "=== Git Tag Manager 安装脚本 ==="
echo ""

# 检查是否已编译
if [ ! -f "$BINARY" ]; then
    echo "未找到编译后的程序，开始编译..."
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    cmake ..
    make -j$(nproc)
    echo "编译完成"
fi

# 创建 ~/.local/bin 目录
mkdir -p "$INSTALL_DIR"

# 创建软链接
if [ -L "$INSTALL_DIR/git-tag-manager" ]; then
    rm "$INSTALL_DIR/git-tag-manager"
fi

ln -sf "$BINARY" "$INSTALL_DIR/git-tag-manager"
echo "已创建软链接: $INSTALL_DIR/git-tag-manager -> $BINARY"

# 检查 PATH 是否包含 ~/.local/bin
if [[ ":$PATH:" != *":$INSTALL_DIR:"* ]]; then
    echo ""
    echo "检测到 ~/.local/bin 不在 PATH 中"
    echo ""
    
    # 检测使用的 shell
    SHELL_NAME=$(basename "$SHELL")
    
    if [ "$SHELL_NAME" = "zsh" ]; then
        RC_FILE="$HOME/.zshrc"
    elif [ "$SHELL_NAME" = "bash" ]; then
        RC_FILE="$HOME/.bashrc"
    else
        RC_FILE="$HOME/.profile"
    fi
    
    # 添加到 PATH
    echo "" >> "$RC_FILE"
    echo "# Git Tag Manager - 添加 ~/.local/bin 到 PATH" >> "$RC_FILE"
    echo 'export PATH="$HOME/.local/bin:$PATH"' >> "$RC_FILE"
    
    echo "已添加以下内容到 $RC_FILE:"
    echo '  export PATH="$HOME/.local/bin:$PATH"'
    echo ""
    echo "请运行以下命令使其生效:"
    echo "  source $RC_FILE"
else
    echo "~/.local/bin 已在 PATH 中"
fi

echo ""
echo "=== 安装完成 ==="
echo ""
echo "使用方法:"
echo "  git-tag-manager --help          显示帮助"
echo "  git-tag-manager --upgrade       升级当前仓库"
echo "  git-tag-manager --force         强制升级"
echo "  git-tag-manager --upgrade --push 升级并推送"
echo "  git-tag-manager                 启动 GUI"
