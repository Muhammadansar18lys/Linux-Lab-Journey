#!/bin/bash
# Build the submission zip: RollNo_Name_OSProject.zip
W="/mnt/c/Users/ASUS/Claude Code/Major assignment completion"
NAME="16902_SheikhMuhammadAnsar_OSProject"
rm -rf /tmp/pkg && mkdir -p "/tmp/pkg/$NAME"
cd "$W/OSProject"
cp -r src Report screenshots "/tmp/pkg/$NAME/"
mkdir -p "/tmp/pkg/$NAME/output_logs"
cp outputs/*.txt "/tmp/pkg/$NAME/output_logs/"
sed 's/\r$//' src/README.md > "/tmp/pkg/$NAME/README.md"
cd /tmp/pkg && rm -f "$W/$NAME.zip" && zip -qr "$W/$NAME.zip" "$NAME"
ls -l "$W/$NAME.zip"; unzip -l "$W/$NAME.zip" | tail -1
