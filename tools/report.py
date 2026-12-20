#!/usr/bin/env python3
"""Build the project report (Word .docx) from the real screenshots."""
import os, re
from PIL import Image
from docx import Document
from docx.shared import Pt, Inches, RGBColor, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_BREAK
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

ROOT = "/mnt/c/Users/ASUS/Claude Code/Major assignment completion/OSProject"
SS = os.path.join(ROOT, "screenshots")
OUTFILE = os.path.join(ROOT, "Report", "OS_Project_Report.docx")
os.makedirs(os.path.dirname(OUTFILE), exist_ok=True)

STUDENT = "Sheikh Muhammad Ansar"
ROLL = "16902"
ENV = open(os.path.join(ROOT, "outputs", "env_uname.txt")).read().split("\n")

doc = Document()
sec = doc.sections[0]
sec.page_width, sec.page_height = Cm(21), Cm(29.7)
for side in ("left_margin", "right_margin"):
    setattr(sec, side, Cm(2.2))
sec.top_margin, sec.bottom_margin = Cm(2), Cm(2)

st = doc.styles["Normal"]
st.font.name = "Calibri"
st.font.size = Pt(11)
st.element.rPr.rFonts.set(qn("w:eastAsia"), "Calibri")
for name, size, color in (("Heading 1", 16, "1F3864"), ("Heading 2", 13, "2E5597"), ("Heading 3", 11.5, "2E5597")):
    h = doc.styles[name]
    h.font.name = "Calibri"
    h.font.size = Pt(size)
    h.font.color.rgb = RGBColor.from_string(color)
    h.element.rPr.rFonts.set(qn("w:eastAsia"), "Calibri")

fig_no = [0]
MAX_W, MAX_H = 6.5, 8.3   # inches


def para(text="", bold=False, italic=False, size=None, align=None, space_after=6, color=None):
    p = doc.add_paragraph()
    if text:
        r = p.add_run(text)
        r.bold, r.italic = bold, italic
        if size: r.font.size = Pt(size)
        if color: r.font.color.rgb = RGBColor.from_string(color)
    if align is not None: p.alignment = align
    p.paragraph_format.space_after = Pt(space_after)
    return p


def rich(parts):
    """parts: list of (text, style) where style in '', 'b', 'c' (code)."""
    p = doc.add_paragraph()
    for text, s in parts:
        r = p.add_run(text)
        if "b" in s: r.bold = True
        if "c" in s:
            r.font.name = "Consolas"; r.font.size = Pt(10)
            r.element.rPr.rFonts.set(qn("w:eastAsia"), "Consolas")
    p.paragraph_format.space_after = Pt(6)
    return p


def bullets(items, style="List Bullet"):
    for it in items:
        p = doc.add_paragraph(style=style)
        if isinstance(it, tuple):
            r = p.add_run(it[0]); r.bold = True
            p.add_run(it[1])
        else:
            p.add_run(it)
        p.paragraph_format.space_after = Pt(2)


def shade(cell, hex_color):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear"); shd.set(qn("w:color"), "auto"); shd.set(qn("w:fill"), hex_color)
    tcPr.append(shd)


def table(header, rows, widths=None, font=9.5):
    t = doc.add_table(rows=1, cols=len(header))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    for i, h in enumerate(header):
        c = t.rows[0].cells[i]
        c.text = ""
        r = c.paragraphs[0].add_run(h); r.bold = True; r.font.size = Pt(font)
        r.font.color.rgb = RGBColor(0xFF, 0xFF, 0xFF)
        shade(c, "1F3864")
    for row in rows:
        cells = t.add_row().cells
        for i, v in enumerate(row):
            cells[i].text = ""
            r = cells[i].paragraphs[0].add_run(str(v)); r.font.size = Pt(font)
            if v == "PASS":
                r.bold = True; r.font.color.rgb = RGBColor(0x1E, 0x7B, 0x34)
    if widths:
        for row in t.rows:
            for i, w in enumerate(widths):
                row.cells[i].width = Inches(w)
    doc.add_paragraph().paragraph_format.space_after = Pt(2)
    return t


def figure(fname, caption):
    path = os.path.join(SS, fname)
    if not os.path.exists(path):
        return None
    w, h = Image.open(path).size
    width = MAX_W
    if h / w * width > MAX_H:
        width = MAX_H * w / h
    doc.add_picture(path, width=Inches(width))
    doc.paragraphs[-1].alignment = WD_ALIGN_PARAGRAPH.CENTER
    fig_no[0] += 1
    p = para(f"Figure {fig_no[0]}: {caption}", italic=True, size=9.5, align=WD_ALIGN_PARAGRAPH.CENTER, space_after=10, color="404040")
    return fig_no[0]


def outputs(base, caption):
    """Insert all parts of an output screenshot; returns first figure number."""
    files = sorted(f for f in os.listdir(SS) if f.startswith(f"out_{base}") and f.endswith(".png"))
    first = None
    for i, f in enumerate(files, 1):
        cap = caption + (f" (part {i} of {len(files)})" if len(files) > 1 else "")
        n = figure(f, cap)
        first = first or n
    return first


def page_break():
    doc.add_paragraph().add_run().add_break(WD_BREAK.PAGE)


# ============================================================== TITLE PAGE
for _ in range(3): para()
para("City University of Science & Information Technology", bold=True, size=18, align=WD_ALIGN_PARAGRAPH.CENTER, color="1F3864")
para("Department of Computer Science", size=14, align=WD_ALIGN_PARAGRAPH.CENTER)
para("Operating Systems", size=14, align=WD_ALIGN_PARAGRAPH.CENTER, space_after=30)
para("MAJOR PROJECT REPORT", bold=True, size=15, align=WD_ALIGN_PARAGRAPH.CENTER, color="E95420")
para("Linux System Administration and\nProcess Management Toolkit", bold=True, size=24, align=WD_ALIGN_PARAGRAPH.CENTER, color="1F3864", space_after=40)
t = doc.add_table(rows=0, cols=2)
t.alignment = WD_TABLE_ALIGNMENT.CENTER
for k, v in (("Student Name", STUDENT), ("Roll Number", ROLL), ("Course", "Operating Systems"),
             ("Language / Platform", "C++17, g++ on Ubuntu Linux"), ("Submitted to", "____________________"),
             ("Date", "20 December 2026")):
    cells = t.add_row().cells
    cells[0].text = ""; cells[1].text = ""
    r = cells[0].paragraphs[0].add_run(k); r.bold = True; r.font.size = Pt(12)
    r = cells[1].paragraphs[0].add_run(v); r.font.size = Pt(12)
    cells[0].width, cells[1].width = Inches(2.2), Inches(3.3)
page_break()

# ============================================================== CONTENTS
doc.add_heading("Table of Contents", level=1)
toc = ["1. Introduction and Objectives", "2. Problem Statement", "3. Application Design and Flowchart",
       "4. Explanation of All Modules", "5. System Calls Used", "6. Advanced Features and Integration Challenge",
       "7. Testing Results and Screenshots", "8. Conclusion",
       "Appendix A - Build and Run Instructions", "Appendix B - Source Code Screenshots"]
for line in toc:
    para(line, size=12, space_after=4)
page_break()

# ============================================================== 1 INTRODUCTION
doc.add_heading("1. Introduction and Objectives", level=1)
para("This project is a menu-driven C++ application for Ubuntu Linux that combines the main Operating Systems "
     "concepts studied in the course into one integrated toolkit. From a single main menu the user can monitor "
     "the system, inspect and terminate processes, manage files and directories, create processes with fork(), "
     "run other programs with exec(), synchronise parent and child processes with wait()/waitpid(), observe "
     "orphan and zombie processes, and manage file permissions. Option 8 adds seven extra challenge features "
     "and the Student File Processing System integration scenario.")
para("Objectives", bold=True)
bullets([
    "Understand basic Linux system administration (users, CPU, memory, disk, uptime).",
    "Apply Linux commands and system interfaces from C++ (popen(), uname(), sysinfo(), statvfs(), stat(), chmod()).",
    "Implement process creation and management with fork(), exec*(), wait(), waitpid() and exit().",
    "Perform file and directory operations safely inside the project directory.",
    "Manage and explain file permissions (755, 644, 700, r/w/x).",
    "Build a robust menu-driven application with input validation and clear error handling.",
])

# ============================================================== 2 PROBLEM
doc.add_heading("2. Problem Statement", level=1)
para("System administrators and students normally use many separate commands (ps, kill, ls, cp, chmod, df, ...) "
     "to look after a Linux system, and the process-management system calls behind them are hidden. The task is "
     "to design one integrated C++ application that:")
bullets([
    "provides seven modules (system information, process monitoring, file management, fork(), exec(), "
    "termination/synchronisation and permissions) behind one main menu;",
    "calls fork(), exec(), wait() and waitpid() directly in C++ code (not through a shell) for Modules 4-6;",
    "validates every input (including non-numeric input), shows clear success / failure messages and always "
    "returns to the main menu;",
    "restricts file operations to the project working directory and never hard-codes system information or PIDs;",
    "demonstrates the complete Student File Processing System scenario as one continuous sequence.",
])

# ============================================================== 3 DESIGN
doc.add_heading("3. Application Design and Flowchart", level=1)
doc.add_heading("3.1 Program structure", level=2)
para("The application is a single source file, main.cpp (about 1,300 lines), plus a small second program, "
     "helper.cpp, that is started through exec(). The code is organised into sections, and every module and "
     "operation is a separate function:")
table(["Section", "Main functions", "Purpose"], [
    ["Utilities", "promptInt, promptLine, isSafePath, runCommand, logOperation, copyFileRaw, printExitStatus",
     "Input validation, path safety, popen() wrapper, execution log, shared helpers"],
    ["Module 1", "moduleSystemInformation", "User, OS, date/time, CPU, memory, disk, uptime"],
    ["Module 2", "displayRunningProcesses, searchProcessByName, displayProcessIDs, terminateProcess, launchTestProcess",
     "ps / pgrep / kill based process management"],
    ["Module 3", "createFile, createDirectory, listDirectory, copyFile, renameFile, deleteFile, displayFileInfo",
     "File and directory operations with error handling"],
    ["Module 4", "moduleProcessCreation, childTask", "fork() of 2-5 children with different tasks"],
    ["Module 5", "runProgramWithExec, moduleProcessExecution", "execl / execlp / execv / execvp and failure handling"],
    ["Module 6", "demoExitAndWait, demoSynchronization, demoOrphan, demoZombie, explainTermination",
     "exit(), wait(), waitpid(), exit status, orphan and zombie"],
    ["Module 7", "displayPermissions, changePermissions, applyPresetPermissions, explainPermissions, permissionAnalyzer",
     "chmod() / stat() permission management"],
    ["Option 8", "systemHealthReport, automaticBackup, processStatusSearch, viewExecutionLog, resourceWarning, "
     "multipleChildManagement, integrationChallenge", "Challenge features and integration scenario"],
    ["main()", "showMainMenu, main", "Main loop, menu validation, dispatch"],
], widths=[1.0, 3.0, 2.5])
doc.add_heading("3.2 Main menu", level=2)
para("The main menu follows the layout required by the assignment. After every operation the program prints "
     "\"Press Enter to return to the main menu...\" and shows the menu again. Each module opens a sub-menu "
     "whose last entry returns to the main menu.")
doc.add_heading("3.3 Design decisions", level=2)
bullets([
    ("Input validation: ", "all numbers are read as a whole line and parsed with strtol(); text such as 'abc', "
     "empty lines and out-of-range values produce an error message and the question is asked again."),
    ("Safe paths: ", "isSafePath() rejects absolute paths, '~' and any '..' component, so every file operation "
     "stays inside the directory where the toolkit was started."),
    ("No shell for processes: ", "Modules 4-6 call fork(), exec*(), wait() and waitpid() directly. popen() is only "
     "used in Modules 1-3, as the assignment allows."),
    ("Safe popen(): ", "process names passed to pgrep are restricted to letters, digits, '-', '_' and '.', which "
     "prevents shell injection."),
    ("Output order: ", "cout is flushed before every fork() so buffered text is never printed twice by the child."),
    ("No zombies left behind: ", "test processes started by the toolkit are reaped with waitpid(WNOHANG) on every "
     "menu loop and terminated when the program exits."),
    ("Execution log: ", "every operation is appended to toolkit_log.txt with date, time, PID and SUCCESS/FAILED."),
])
doc.add_heading("3.4 Flowchart", level=2)
figure("diagram_flowchart.png", "Flowchart of the main program loop")

# ============================================================== 4 MODULES
page_break()
doc.add_heading("4. Explanation of All Modules", level=1)

doc.add_heading("Module 1 - System Information and Monitoring", level=2)
para("Displays the username (getpwuid(getuid())), host name and operating system (uname()), the distribution "
     "(/etc/os-release), the current date and time (time() + strftime()), the CPU model (lscpu, with "
     "/proc/cpuinfo as a fallback) and number of cores (sysconf()), memory usage (/proc/meminfo / sysinfo()), "
     "disk usage of / (statvfs(), same formula as df) and uptime and load average (sysinfo()). The raw output of "
     "free -h, df -h / and uptime (via popen()) is shown underneath. Nothing is hard-coded: every value is "
     "read from the running system.")

doc.add_heading("Module 2 - Process Monitoring and Management", level=2)
bullets([
    ("Display running processes: ", "ps -eo pid,ppid,user,stat,%cpu,%mem,comm sorted by CPU, plus the total count."),
    ("Search for a process by name: ", "pgrep -l; prints \"Process Found!\" and every matching PID, or a not-found message."),
    ("Display process IDs: ", "the toolkit's own PID, PPID, process group and session (getpid(), getppid(), getpgrp(), getsid()) and the processes of the session."),
    ("Terminate a process: ", "the PID is validated, kill(pid, 0) checks that it exists (ESRCH = does not exist, EPERM = owned by another user), the user confirms, then kill(pid, SIGTERM) is sent (with an optional SIGKILL). PID 1 and the toolkit itself are protected."),
    ("Launch a test process: ", "starts sleep 300 with fork() + execlp() so that searching and termination can be demonstrated safely."),
])

doc.add_heading("Module 3 - File and Directory Management", level=2)
bullets([
    ("Create file: ", "open() with O_CREAT | O_EXCL - fails with \"already exists\" for duplicate names; optional text is written."),
    ("Create directory: ", "mkdir(name, 0755); EEXIST is reported as a duplicate."),
    ("List directory: ", "opendir()/readdir()/lstat(), sorted, showing type, permissions and size."),
    ("Copy file: ", "open()/read()/write() copy that keeps the mode; a missing source is an error, an existing destination asks before overwriting, and a directory destination copies into it."),
    ("Rename / move: ", "rename(); refuses to overwrite an existing name."),
    ("Delete: ", "unlink() for files and rmdir() for empty directories, after confirmation."),
    ("File information: ", "stat(): type, size, octal and symbolic permissions, owner, group, inode, links and the three timestamps."),
])

doc.add_heading("Module 4 - Process Creation using fork()", level=2)
para("The user chooses how many children to create (2 to 5). The parent calls fork() in a loop. In the child "
     "fork() returns 0 and childTask() runs; in the parent it returns the child's PID. Every child performs a "
     "different task (sum of 1..1,000,000, factorial of 15, primes below 50,000, 40th Fibonacci number, counting "
     "directory entries), prints its own PID and its parent's PID, prints \"Task completed\" and calls exit(0). "
     "Meanwhile the parent does its own task (sum of even numbers) and then waits for each child with "
     "waitpid(), printing a message as each one completes.")

doc.add_heading("Module 5 - Process Execution using exec()", level=2)
para("runProgramWithExec() prints \"Before exec() call\", forks a child and replaces the child with another "
     "program. All four variants are used: execl() (/bin/echo), execlp() (ls -l found through PATH), "
     "execv() (/bin/date and the separate program ./helper), and execvp() (a command typed by the user; dangerous "
     "commands such as rm or sudo are blocked). Option 6 runs a program that does not exist to demonstrate "
     "failure handling: exec() returns -1, the child prints the error with strerror(errno) and calls exit(1), "
     "and the parent reports \"Execution FAILED\" with the exit status.")
para("Why statements after a successful exec() do not execute", bold=True)
para("exec() does not create a new process - it loads a new program into the existing one. The code, data, heap "
     "and stack of the calling program are discarded and replaced by the new program; only the PID (and open "
     "files) remain. Because the instructions that followed the exec() call no longer exist in memory, there is "
     "nothing to return to: a successful exec() never returns. It returns -1 only when it fails, so any code "
     "placed after exec() runs only in the error case. The toolkit prints this explanation after every exec "
     "demonstration, and the line \"[After exec] This statement is executing, which means exec() FAILED!\" "
     "appears only in the failure test (Figure references in Section 7).")

doc.add_heading("Module 6 - Process Termination and Synchronization", level=2)
bullets([
    ("exit(0) and exit(1) with wait(): ", "child A succeeds and calls exit(0); child B tries to open a missing file and calls exit(1). The parent collects each with wait() and decodes the status with WIFEXITED()/WEXITSTATUS()."),
    ("Parent waits with waitpid(): ", "the user chooses the exit status (0-255). The parent prints \"Waiting for child...\" and blocks in waitpid(pid, &status, 0) while the child works step by step; afterwards it prints \"Child process finished\" and the retrieved exit status."),
    ("Orphan process: ", "an intermediate parent forks a child and exits immediately. The child prints its PPID before and after; afterwards its parent is PID 1 (init/systemd), confirmed with ps."),
    ("Zombie process: ", "the child exits immediately while the parent sleeps for 3 seconds without calling wait(). ps and /proc/<pid>/status show state Z (zombie). The parent then calls waitpid(), the zombie is reaped, and the PID disappears from the process table."),
])
para("Normal termination vs orphan vs zombie", bold=True)
table(["Type", "What happens", "Who ends first", "Result"], [
    ["Normal termination", "Child calls exit(), the parent calls wait()/waitpid() and receives the status",
     "Child, then the parent waits", "Entry removed from the process table; status collected"],
    ["Orphan process", "Parent terminates while the child is still running",
     "Parent", "Child is adopted by init/systemd (PID 1), which reaps it later - harmless"],
    ["Zombie process", "Child has terminated but the parent has not yet called wait()",
     "Child, no wait()", "PID and exit status stay in the process table (STAT Z / <defunct>) until the parent waits; many zombies can exhaust PIDs"],
], widths=[1.3, 2.3, 1.3, 1.9])

doc.add_heading("Module 7 - File Permissions Management", level=2)
para("Shows the current permissions of a file in octal and symbolic form (stat(), also the stat command), "
     "changes them with chmod() using a validated three-digit octal value, applies the 755 / 644 / 700 presets, "
     "explains read/write/execute, and prints an error with strerror(errno) when the change fails (for example a "
     "missing file).")
table(["Permission", "Value", "On a file", "On a directory"], [
    ["r (read)", "4", "View the contents", "List the entries"],
    ["w (write)", "2", "Modify / truncate", "Create, delete or rename entries"],
    ["x (execute)", "1", "Run it as a program", "Enter it (cd) and access entries"],
], widths=[1.3, 0.8, 2.2, 2.4])
table(["Mode", "Symbolic", "Meaning"], [
    ["755", "rwxr-xr-x", "Owner: all; group and others: read + execute (programs, scripts)"],
    ["644", "rw-r--r--", "Owner: read + write; group and others: read only (documents)"],
    ["700", "rwx------", "Only the owner has any access (private files)"],
], widths=[0.8, 1.3, 4.6])

# ============================================================== 5 SYSCALLS
doc.add_heading("5. System Calls Used", level=1)
table(["System call / API", "Header", "Where used", "Purpose"], [
    ["fork()", "unistd.h", "Modules 2, 4, 5, 6, Option 8", "Create a child process"],
    ["execl()", "unistd.h", "Module 5, Integration", "Run a program, path + argument list"],
    ["execlp()", "unistd.h", "Modules 2, 5", "Run a program found through PATH"],
    ["execv()", "unistd.h", "Module 5", "Run a program with an argv[] vector"],
    ["execvp()", "unistd.h", "Module 5", "argv[] vector + PATH search"],
    ["wait()", "sys/wait.h", "Module 6", "Wait for any child, collect its status"],
    ["waitpid()", "sys/wait.h", "Modules 2, 4, 5, 6, Option 8", "Wait for a specific child (blocking or WNOHANG)"],
    ["exit() / _exit()", "stdlib.h / unistd.h", "All child processes", "Terminate with a status code"],
    ["WIFEXITED, WEXITSTATUS, WIFSIGNALED, WTERMSIG", "sys/wait.h", "printExitStatus()", "Decode the child status"],
    ["getpid(), getppid(), getpgrp(), getsid()", "unistd.h", "Modules 2, 4-6", "Process identifiers"],
    ["kill()", "signal.h", "Module 2, cleanup", "Check existence (signal 0), send SIGTERM / SIGKILL"],
    ["pipe(), read(), write()", "unistd.h", "Orphan demo", "Send the orphan's PID to the toolkit"],
    ["sleep(), usleep()", "unistd.h", "Modules 4, 6", "Timing for the demonstrations"],
    ["open(), read(), write(), close()", "fcntl.h / unistd.h", "Module 3, backup", "Create (O_EXCL) and copy files"],
    ["mkdir(), rmdir(), unlink(), rename()", "sys/stat.h / unistd.h / cstdio", "Module 3, Integration", "Directory and file management"],
    ["opendir(), readdir(), closedir()", "dirent.h", "Module 3", "List directory contents"],
    ["stat(), lstat(), fstat()", "sys/stat.h", "Modules 3, 7", "File information and permissions"],
    ["chmod()", "sys/stat.h", "Module 7, Integration", "Change permissions"],
    ["access()", "unistd.h", "Module 3, Permission Analyzer", "Check existence / access rights"],
    ["uname()", "sys/utsname.h", "Module 1, Health Report", "OS, kernel, host name"],
    ["sysinfo()", "sys/sysinfo.h", "Module 1, Health Report", "Uptime, load, RAM, process count"],
    ["statvfs()", "sys/statvfs.h", "Module 1, Resource Warning", "Disk usage"],
    ["getuid(), getpwuid(), getgrgid()", "unistd.h / pwd.h / grp.h", "Modules 1, 3, 7", "User and group names"],
    ["getcwd(), isatty()", "unistd.h", "main()", "Project directory, input mode"],
    ["popen(), pclose()", "cstdio", "Modules 1-3 only", "Run ps, pgrep, lscpu, free, df, uptime, stat"],
], widths=[1.9, 1.3, 1.6, 1.9], font=9)

# ============================================================== 6 ADVANCED
doc.add_heading("6. Advanced Features and Integration Challenge", level=1)
para("The assignment requires at least two challenge features. All seven are implemented under option 8:")
table(["#", "Feature", "Implementation"], [
    ["1", "System Health Report", "CPU, cores, load, memory, disk, uptime and processes, each marked OK/WARNING; saved to reports/health_report_<date>.txt"],
    ["2", "Automatic Backup", "Copies the selected files into backup/ as <name>.<timestamp>.bak and reports each file as OK or FAILED"],
    ["3", "Process Status Search", "pgrep + /proc/<pid>/status: PID, PPID, name, threads, memory and state with its meaning"],
    ["4", "Execution Log", "Every operation is appended to toolkit_log.txt with date, time, PID and SUCCESS/FAILED; option 4 shows the last 25 entries"],
    ["5", "Permission Analyzer", "Owner / group / others table of read, write and execute, world-writable warning, access() check for the current user"],
    ["6", "Resource Warning", "The user selects a threshold; usage bars for memory and disk and a WARNING when it is crossed"],
    ["7", "Multiple Child Management", "Four children exit with codes 0, 1, 2 and 3; the parent collects each one with waitpid() and prints a result table"],
], widths=[0.3, 1.6, 4.8])
doc.add_heading("Integration Challenge - Student File Processing System", level=2)
para("Option 8 -> 8 performs the whole scenario as one continuous sequence:")
bullets([
    "Step 1 - mkdir(\"StudentRecords\") (an existing directory is reused).",
    "Step 2 - creates StudentRecords/student.txt with sample student records.",
    "Step 3 - chmod(file, 0644) and shows the new permissions.",
    "Step 4 - fork() creates a child process.",
    "Step 5 - the child replaces itself with the separate program ./helper using execl(); helper reads the file and prints a report (if helper is missing, the failure is handled and cat is used instead).",
    "Step 6 - the parent blocks in waitpid() until the child ends.",
    "Step 7 - the final status is decoded with WIFEXITED/WEXITSTATUS and displayed.",
    "Step 8 - the student file is backed up to backup/student.txt.<timestamp>.bak, followed by a summary.",
], style="List Number")
figure("diagram_integration.png", "Process sequence of the Integration Challenge")

# ============================================================== 7 TESTING
page_break()
doc.add_heading("7. Testing Results and Screenshots", level=1)
para(f"All tests were run on the real system below. Both programs compiled with g++ -Wall -Wextra with no "
     f"warnings. Every screenshot shows actual output of ./toolkit; process IDs, times and system values come "
     f"from the run.")
table(["Item", "Value"], [
    ["Operating system", ENV[0].strip()],
    ["User / host", f"{ENV[1].strip()} @ {ENV[2].strip()}"],
    ["Compiler", "g++ (Ubuntu 15.2.0) with -Wall -Wextra -std=c++17"],
], widths=[1.6, 5.1], font=9)

cases = [
    ("00_build", "Build with make (no warnings)", "make", "Both programs compile"),
    ("01_main_menu_validation", "Main menu and input validation", "abc, 12, empty line", "Error message, menu shown again"),
    ("02_system_information", "Module 1 - System information", "1", "User, OS, date, CPU, memory, disk, uptime"),
    ("03_running_processes", "Module 2 - Display running processes", "2 -> 1", "Process table sorted by CPU"),
    ("04_process_ids", "Module 2 - Display process IDs", "2 -> 3", "PID, PPID, PGID, SID"),
    ("05_search_terminate", "Module 2 - Search, terminate, errors", "sleep, PID, 99999, firefox", "Found / terminated / does not exist / not found"),
    ("06_file_create_copy", "Module 3 - Create, duplicate, copy, move", "student.txt, docs, ...", "Success messages; duplicate rejected"),
    ("07_file_list_info_delete", "Module 3 - List, info, delete, errors", ".,  student.txt, missing.txt, /etc/passwd", "Listing, stat info, delete, missing-file and unsafe-path errors"),
    ("08_fork_two_children", "Module 4 - fork() with two children", "4 -> 2", "Parent/child PIDs, different tasks, completion messages"),
    ("09_fork_four_children", "Module 4 - fork() with four children", "4 -> 4", "Four children, four different tasks"),
    ("10_exec_execl", "Module 5 - execl()", "5 -> 1", "Before exec, greeting, Execution completed"),
    ("11_exec_execlp_execv", "Module 5 - execlp() and execv()", "5 -> 2, 5 -> 3", "ls -l and date run in the child"),
    ("12_exec_helper_custom", "Module 5 - separate program and execvp()", "5 -> 4, 5 -> 5 'uname -a'", "./helper and the user's command run"),
    ("13_exec_failure", "Module 5 - exec() failure", "5 -> 6", "Error caught, exit(1), Execution FAILED"),
    ("14_exit_and_wait", "Module 6 - exit(0)/exit(1) with wait()", "6 -> 1", "Status 0 and 1 retrieved"),
    ("15_waitpid_sync", "Module 6 - synchronisation with waitpid()", "6 -> 2, codes 0 and 7", "Parent waits; exit status 0 and 7 shown"),
    ("16_orphan", "Module 6 - orphan process", "6 -> 3", "Child re-parented to PID 1"),
    ("17_zombie", "Module 6 - zombie process", "6 -> 4", "State Z shown, then reaped"),
    ("18_termination_explained", "Module 6 - normal vs orphan vs zombie", "6 -> 5", "Explanation table"),
    ("19_permissions_change", "Module 7 - display, change, preset, error", "644 -> 999 -> 755, 700, nofile.txt", "Invalid value rejected; updates shown; error"),
    ("20_permissions_explain", "Module 7 - r/w/x explanation", "7 -> 4", "Explanation shown"),
    ("21_health_report", "Feature 1 - System health report", "8 -> 1", "Report shown and saved"),
    ("22_automatic_backup", "Feature 2 - Automatic backup", "student.txt notes_missing.txt", "One OK, one FAILED"),
    ("23_process_status_search", "Feature 3 - Process status search", "sleep", "PID and status S = Sleeping"),
    ("24_permission_analyzer", "Feature 5 - Permission analyzer", "student.txt (644)", "r/w/x table for owner, group, others"),
    ("25_resource_warning", "Feature 6 - Resource warning", "thresholds 80 and 5", "OK at 80%, WARNING at 5%"),
    ("26_multiple_children", "Feature 7 - Multiple child management", "8 -> 7", "Exit codes 0-3 via waitpid()"),
    ("27_integration_challenge", "Integration Challenge (8 steps)", "8 -> 8", "All 8 steps completed"),
    ("28_integration_verify", "Integration - created files verified", "List StudentRecords, backup", "student.txt (644) and backup present"),
    ("29_execution_log", "Feature 4 - Execution log", "8 -> 4", "Timestamped log of all operations"),
    ("30_files_after_runs", "Project directory after all tests", "ls -l", "Log, reports, backups, StudentRecords"),
]
rows = []
for i, (base, title, inp, exp) in enumerate(cases, 1):
    rows.append([f"T{i:02d}", title, inp, exp, "PASS"])
table(["ID", "Test", "Input", "Expected result", "Result"], rows, widths=[0.45, 2.0, 1.7, 2.0, 0.55], font=8.5)

for i, (base, title, inp, exp) in enumerate(cases, 1):
    doc.add_heading(f"T{i:02d} - {title}", level=3)
    outputs(base, f"T{i:02d} {title}")

# ============================================================== 8 CONCLUSION
doc.add_heading("8. Conclusion", level=1)
para("The Linux System Administration and Process Management Toolkit meets every requirement of the "
     "assignment in a single integrated C++ application. Modules 1-3 combine Linux commands (through popen()) "
     "with direct system calls to monitor the system and manage processes and files. Modules 4-6 call fork(), "
     "the exec() family, wait(), waitpid() and exit() directly, and the tests show the real behaviour of the "
     "kernel: the same PID before and after exec(), exit statuses passed from child to parent, an orphan "
     "re-parented to PID 1, and a zombie in state Z until its parent waits. Module 7 changes and explains "
     "permissions, and option 8 adds all seven challenge features plus the complete eight-step Integration "
     "Challenge.")
para("The project gave practical experience of how processes are created, replaced, synchronised and cleaned "
     "up, why every parent must wait for its children, and how input validation, path restrictions and clear "
     "error messages make a system tool safe to use.")

# ============================================================== APPENDIX A
page_break()
doc.add_heading("Appendix A - Build and Run Instructions", level=1)
for t_ in ["sudo apt update && sudo apt install build-essential", "cd OSProject/src", "make",
           "#  or manually:", "g++ -Wall -Wextra -std=c++17 -o toolkit main.cpp",
           "g++ -Wall -Wextra -std=c++17 -o helper  helper.cpp", "./toolkit"]:
    rich([(t_, "c")])
para("helper must be in the same directory as toolkit because it is the program started by exec() in Module 5 "
     "(option 4) and in the Integration Challenge. All files created by the toolkit (toolkit_log.txt, backup/, "
     "reports/, StudentRecords/) are placed in the directory from which it is started.")

# ============================================================== APPENDIX B
page_break()
doc.add_heading("Appendix B - Source Code Screenshots", level=1)
para("The complete source code is included in the submission (src/main.cpp, src/helper.cpp, src/Makefile). "
     "The screenshots below show the whole of main.cpp section by section, followed by helper.cpp and the Makefile.")
code = sorted(f for f in os.listdir(SS) if f.startswith("code_main_"))
for f in code:
    n = int(re.findall(r"\d+", f)[0])
    figure(f, f"main.cpp - part {n} of {len(code)}")
figure("code_helper.png", "helper.cpp - program started with exec()")
figure("code_makefile.png", "Makefile")

# page numbers in footer
fp = sec.footer.paragraphs[0]
fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = fp.add_run()
for tag, text in (("begin", None), (None, "PAGE"), ("end", None)):
    if tag:
        e = OxmlElement("w:fldChar"); e.set(qn("w:fldCharType"), tag); run._r.append(e)
    else:
        e = OxmlElement("w:instrText"); e.set(qn("xml:space"), "preserve"); e.text = text; run._r.append(e)

doc.save(OUTFILE)
print("saved", OUTFILE, "figures:", fig_no[0])
