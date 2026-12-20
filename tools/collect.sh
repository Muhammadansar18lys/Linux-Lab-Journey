#!/bin/bash
D="/mnt/c/Users/ASUS/Claude Code/Major assignment completion/OSProject/outputs"
mkdir -p "$D"
cp ~/OSProject/out/*.txt "$D/"
ls "$D" | wc -l
