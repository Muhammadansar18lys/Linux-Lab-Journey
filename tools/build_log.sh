#!/bin/bash
# Produce a real build transcript (commands + output) for the build screenshot.
W="/mnt/c/Users/ASUS/Claude Code/Major assignment completion/OSProject"
P="$(whoami)@$(hostname):~/OSProject\$"
cd ~/OSProject
{
  echo "$P g++ --version | head -1"; g++ --version | head -1
  echo "$P make clean"; make clean
  echo "$P make"; make 2>&1
  echo "$P ls -l main.cpp helper.cpp Makefile toolkit helper"; ls -l main.cpp helper.cpp Makefile toolkit helper
} > "$W/outputs/build.txt"
python3 "$W/tools/render.py"
