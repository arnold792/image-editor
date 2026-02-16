#!/bin/bash

set -e

DEPS_DIR="external"
mkdir -p ${DEPS_DIR}
cd ${DEPS_DIR}

echo "Setting up dependencies..."

# GLFW
if [ ! -d "glfw" ]; then
    echo "Cloning GLFW..."
    git clone --depth 1 --branch 3.3.8 https://github.com/glfw/glfw.git
fi

# GLAD - using a simpler approach
if [ ! -d "glad" ]; then
    echo "Cloning GLAD..."
    git clone --depth 1 https://github.com/Dav1dde/glad.git
fi

# GLM
if [ ! -d "glm" ]; then
    echo "Cloning GLM..."
    git clone --depth 1 --branch 0.9.9.8 https://github.com/g-truc/glm.git
fi

# Dear ImGui
if [ ! -d "imgui" ]; then
    echo "Cloning Dear ImGui..."
    git clone --depth 1 --branch v1.89.9 https://github.com/ocornut/imgui.git
fi

# STB
if [ ! -d "stb" ]; then
    echo "Cloning STB..."
    git clone --depth 1 https://github.com/nothings/stb.git
fi

echo "Dependencies setup complete!"
