#!/bin/bash

echo "==================================="
echo "编译 Git Tag Manager (Qt + CMake)"
echo "==================================="

# 检查依赖
if ! command -v cmake &> /dev/null; then
    echo "❌ 错误: 未找到 cmake"
    exit 1
fi

if ! command -v qmake &> /dev/null; then
    echo "❌ 错误: 未找到 Qt"
    echo "请安装: sudo apt-get install qtbase5-dev"
    exit 1
fi

echo "✓ 依赖检查通过"

# 创建 build 目录
mkdir -p build
cd build

# CMake 配置
echo ""
echo "运行 CMake..."
cmake ..

# 编译
echo ""
echo "编译..."
make -j$(nproc)

if [ $? -eq 0 ]; then
    echo ""
    echo "==================================="
    echo "✓ 编译成功！"
    echo "==================================="
    echo ""
    echo "运行程序:"
    echo "  ./build/git-tag-manager /home/dzy/proj"
    echo ""
else
    echo ""
    echo "❌ 编译失败"
    exit 1
fi
