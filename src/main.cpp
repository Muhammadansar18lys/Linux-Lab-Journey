/*
 * ============================================================================
 *   LINUX SYSTEM ADMINISTRATION AND PROCESS MANAGEMENT TOOLKIT
 * ----------------------------------------------------------------------------
 *   City University of Science & Information Technology
 *   Department of Computer Science  -  Operating Systems (Major Project)
 *
 *   File    : main.cpp
 *   Build   : g++ -Wall -Wextra -std=c++17 -o toolkit main.cpp
 *             g++ -Wall -Wextra -std=c++17 -o helper  helper.cpp
 *             (or simply run:  make)
 *   Run     : ./toolkit
 *
 *   One integrated, menu-driven application that covers:
 *     Module 1  System Information and Monitoring
 *     Module 2  Process Monitoring and Management
 *     Module 3  File and Directory Management
 *     Module 4  Process Creation using fork()
 *     Module 5  Process Execution using exec()
 *     Module 6  Process Termination and Synchronization
 *     Module 7  File Permissions Management
 *     Option 8  Advanced Features (7 challenge features + Integration Challenge)
 *
 *   Modules 1-3 use Linux commands (through popen()) and direct system calls.
 *   Modules 4-6 call fork(), exec*(), wait(), waitpid() and exit() DIRECTLY.
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <climits>
#include <ctime>

#include <unistd.h>       // fork, exec*, getpid, getppid, sleep, access ...
#include <fcntl.h>        // open flags
#include <dirent.h>       // opendir / readdir
#include <pwd.h>          // getpwuid  (user name)
#include <grp.h>          // getgrgid  (group name)
#include <signal.h>       // kill, SIGTERM, SIGKILL
#include <sys/types.h>
#include <sys/stat.h>     // stat, chmod, mkdir
#include <sys/wait.h>     // wait, waitpid, WIFEXITED ...
#include <sys/utsname.h>  // uname
#include <sys/sysinfo.h>  // sysinfo (uptime, load, RAM)
#include <sys/statvfs.h>  // statvfs (disk usage)

using namespace std;
typedef unsigned long long ull;

// ============================================================================
//  GLOBAL CONFIGURATION
// ============================================================================
static const string LOG_FILE    = "toolkit_log.txt";   // Execution log (feature 4)
static const string BACKUP_DIR  = "backup";            // Automatic backups (feature 2)
static const string REPORT_DIR  = "reports";           // Health reports   (feature 1)
static const string HELPER_PROG = "./helper";          // Program launched with exec()

static string         g_projectDir;        // working directory captured at start-up
static bool           g_echoInput = false; // echo typed input when stdin is not a terminal
static vector<pid_t>  g_testProcesses;     // test processes started from Module 2

// ============================================================================
//  SECTION 0 : COMMON UTILITY FUNCTIONS
// ============================================================================

// Remove leading / trailing white space.
static string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// Current local date/time formatted with strftime().
static string currentDateTime(const char* fmt = "%Y-%m-%d %H:%M:%S") {
    time_t now = time(nullptr);
    struct tm lt;
    localtime_r(&now, &lt);
    char buf[80];
    strftime(buf, sizeof buf, fmt, &lt);
    return buf;
}

// FEATURE 4 - Execution Log: every operation is appended with date and time.
static void logOperation(const string& operation, bool success = true) {
    ofstream log(g_projectDir + "/" + LOG_FILE, ios::app);
    if (log) {
        log << "[" << currentDateTime() << "] [PID " << getpid() << "] "
            << (success ? "SUCCESS" : "FAILED ") << " | " << operation << "\n";
    }
}

// Run a Linux command with popen() and return everything it printed.
static string runCommand(const string& cmd) {
    string result;
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";
    char buffer[512];
    while (fgets(buffer, sizeof buffer, pipe) != nullptr) result += buffer;
    pclose(pipe);
    return result;
}

// Human readable byte sizes (B, KB, MB, GB, TB).
static string formatBytes(ull bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    int i = 0;
    while (value >= 1024.0 && i < 4) { value /= 1024.0; ++i; }
    ostringstream out;
    out << fixed << setprecision(2) << value << " " << units[i];
    return out.str();
}

// Seconds -> "x day(s), y hour(s), z minute(s)".
static string formatUptime(long seconds) {
    long d = seconds / 86400, h = (seconds % 86400) / 3600, m = (seconds % 3600) / 60;
    ostringstream out;
    if (d > 0) out << d << " day(s), ";
    out << h << " hour(s), " << m << " minute(s)";
    return out.str();
}

// Section heading in the style required by the assignment.
static void printHeader(const string& title) {
    cout << "\n-------- " << title << " --------\n" << endl;
}

// Print a percentage bar such as [##########----------] 50.0%
static string usageBar(double percent, int width = 30) {
    int filled = static_cast<int>(percent / 100.0 * width + 0.5);
    if (filled > width) filled = width;
    if (filled < 0) filled = 0;
    ostringstream out;
    out << "[" << string(filled, '#') << string(width - filled, '-') << "] "
        << fixed << setprecision(1) << percent << "%";
    return out.str();
}

// Kill (optionally) and reap test processes started from Module 2 so that
// they never remain as zombies.
static void reapTestProcesses(bool terminateAll) {
    for (auto it = g_testProcesses.begin(); it != g_testProcesses.end();) {
        if (terminateAll) kill(*it, SIGTERM);
        int status;
        pid_t r = waitpid(*it, &status, terminateAll ? 0 : WNOHANG);
        if (r == *it || r == -1) it = g_testProcesses.erase(it);
        else ++it;
    }
}

// Called when standard input is closed (Ctrl+D or end of an input file).
static void handleEndOfInput() {
    cout << "\n\n[!] End of input reached. Exiting the toolkit safely." << endl;
    reapTestProcesses(true);
    logOperation("Toolkit closed (end of input)");
    exit(0);
}

// Read one line from the user. Exits cleanly on EOF.
static string readInputLine() {
    string line;
    if (!getline(cin, line)) handleEndOfInput();
    line = trim(line);
    if (g_echoInput) cout << line << endl;   // makes batch transcripts readable
    return line;
}

// Prompt until a non-empty line is entered (unless allowEmpty is true).
static string promptLine(const string& prompt, bool allowEmpty = false) {
    while (true) {
        cout << prompt << flush;
        string s = readInputLine();
        if (!s.empty() || allowEmpty) return s;
        cout << "  [!] Input cannot be empty. Please try again." << endl;
    }
}

// INPUT VALIDATION: read an integer in [minV, maxV]; rejects non-numeric text.
static int promptInt(const string& prompt, int minV, int maxV) {
    while (true) {
        string s = promptLine(prompt);
        char* end = nullptr;
        errno = 0;
        long v = strtol(s.c_str(), &end, 10);
        if (end == s.c_str() || *end != '\0' || errno == ERANGE) {
            cout << "  [!] Invalid input '" << s << "'. Please enter a numeric value." << endl;
            continue;
        }
        if (v < minV || v > maxV) {
            cout << "  [!] Invalid choice. Please enter a number between "
                 << minV << " and " << maxV << "." << endl;
            continue;
        }
        return static_cast<int>(v);
    }
}

// Yes / No confirmation.
static bool confirm(const string& question) {
    while (true) {
        string a = promptLine(question + " (y/n): ");
        if (a == "y" || a == "Y" || a == "yes") return true;
        if (a == "n" || a == "N" || a == "no")  return false;
        cout << "  [!] Please answer 'y' or 'n'." << endl;
    }
}

static void pressEnterToContinue() {
    cout << "\nPress Enter to return to the main menu..." << flush;
    string dummy;
    if (!getline(cin, dummy)) handleEndOfInput();
    if (g_echoInput) cout << endl;
}

// SECURITY: restrict every file operation to the project working directory.
// Absolute paths, '~' and any '..' component are rejected.
static bool isSafePath(const string& path, string& reason) {
    if (path.empty())        { reason = "Path is empty."; return false; }
    if (path[0] == '/')      { reason = "Absolute paths are not allowed (operations are restricted to the project directory)."; return false; }
    if (path[0] == '~')      { reason = "Home-directory paths are not allowed (operations are restricted to the project directory)."; return false; }
    stringstream ss(path);
    string part;
    while (getline(ss, part, '/')) {
        if (part == "..") { reason = "'..' is not allowed (you cannot leave the project directory)."; return false; }
    }
    return true;
}

// Ask for a path and validate it; returns false (with a message) if unsafe.
static bool promptSafePath(const string& prompt, string& path) {
    path = promptLine(prompt);
    string reason;
    if (!isSafePath(path, reason)) {
        cout << "Error: " << reason << endl;
        logOperation("Rejected unsafe path '" + path + "'", false);
        return false;
    }
    return true;
}

// Names used with pgrep must be simple (prevents shell injection in popen()).
static bool isValidProcessName(const string& name) {
    if (name.empty() || name.size() > 32) return false;
    for (char c : name)
        if (!isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_' && c != '.') return false;
    return true;
}

// File type as text.
static string fileTypeString(mode_t m) {
    if (S_ISREG(m))  return "Regular file";
    if (S_ISDIR(m))  return "Directory";
    if (S_ISLNK(m))  return "Symbolic link";
    if (S_ISFIFO(m)) return "FIFO / pipe";
    if (S_ISSOCK(m)) return "Socket";
    if (S_ISCHR(m))  return "Character device";
    if (S_ISBLK(m))  return "Block device";
    return "Unknown";
}

// Symbolic permissions, e.g. -rwxr-xr-x
static string permissionString(mode_t m) {
    string s;
    s += S_ISDIR(m) ? 'd' : (S_ISLNK(m) ? 'l' : '-');
    const char rwx[] = "rwx";
    for (int i = 0; i < 9; ++i) s += (m & (1 << (8 - i))) ? rwx[i % 3] : '-';
    return s;
}

// Octal permissions, e.g. 755
static string octalString(mode_t m) {
    char buf[8];
    snprintf(buf, sizeof buf, "%03o", static_cast<unsigned>(m & 0777));
    return buf;
}

// Copy a file with the open()/read()/write() system calls.
static bool copyFileRaw(const string& src, const string& dst, string& err) {
    int in = open(src.c_str(), O_RDONLY);
    if (in < 0) { err = strerror(errno); return false; }
    struct stat st;
    if (fstat(in, &st) != 0) { err = strerror(errno); close(in); return false; }
    int out = open(dst.c_str(), O_WRONLY | O_CREAT | O_TRUNC, st.st_mode & 0777);
    if (out < 0) { err = strerror(errno); close(in); return false; }
    char buf[8192];
    ssize_t n;
    while ((n = read(in, buf, sizeof buf)) > 0) {
        ssize_t off = 0;
        while (off < n) {
            ssize_t w = write(out, buf + off, n - off);
            if (w < 0) { err = strerror(errno); close(in); close(out); return false; }
            off += w;
        }
    }
    if (n < 0) { err = strerror(errno); close(in); close(out); return false; }
    close(in);
    close(out);
    return true;
}

// Decode a wait()/waitpid() status value and print it.
static void printExitStatus(const string& who, pid_t pid, int status) {
    if (WIFEXITED(status)) {
        cout << who << " (PID " << pid << ") terminated normally. Exit status: "
             << WEXITSTATUS(status) << endl;
    } else if (WIFSIGNALED(status)) {
        cout << who << " (PID " << pid << ") was killed by signal " << WTERMSIG(status)
             << " (" << strsignal(WTERMSIG(status)) << ")" << endl;
    } else {
        cout << who << " (PID " << pid << ") changed state (status " << status << ")" << endl;
    }
}

// Process state letter -> description (from /proc/<pid>/status or ps STAT).
static string describeState(char s) {
    switch (s) {
        case 'R': return "Running";
        case 'S': return "Sleeping (interruptible wait)";
        case 'D': return "Uninterruptible sleep (usually I/O)";
        case 'Z': return "Zombie (terminated, not yet reaped)";
        case 'T': return "Stopped";
        case 't': return "Stopped by debugger";
        case 'I': return "Idle kernel thread";
        case 'X': return "Dead";
        default : return "Unknown";
    }
}

// Read a "Key:" field from /proc/<pid>/status.
static string procStatusField(pid_t pid, const string& key) {
    ifstream f("/proc/" + to_string(pid) + "/status");
    string line;
    while (getline(f, line))
        if (line.rfind(key + ":", 0) == 0) return trim(line.substr(key.size() + 1));
    return "";
}

// ---------- System statistics shared by Module 1 and the Advanced Features ----------
struct MemoryStats { ull total = 0, available = 0, used = 0; double percent = 0; bool ok = false; };
struct DiskStats   { ull total = 0, used = 0, avail = 0;     double percent = 0; bool ok = false; };

static MemoryStats getMemoryStats() {
    MemoryStats m;
    ull memFree = 0;
    bool haveAvailable = false;
    ifstream f("/proc/meminfo");
    string key, rest;
    ull value;
    while (f >> key >> value) {
        getline(f, rest);
        if (key == "MemTotal:")          m.total = value * 1024;
        else if (key == "MemAvailable:") { m.available = value * 1024; haveAvailable = true; }
        else if (key == "MemFree:")      memFree = value * 1024;
    }
    if (m.total == 0) {                               // fallback: sysinfo() system call
        struct sysinfo si;
        if (sysinfo(&si) == 0) {
            m.total = static_cast<ull>(si.totalram) * si.mem_unit;
            memFree = static_cast<ull>(si.freeram) * si.mem_unit;
        }
    }
    if (!haveAvailable) m.available = memFree;
    if (m.total > 0) {
        m.used = m.total - m.available;
        m.percent = 100.0 * m.used / m.total;
        m.ok = true;
    }
    return m;
}

static DiskStats getDiskStats(const string& path = "/") {
    DiskStats d;
    struct statvfs v;
    if (statvfs(path.c_str(), &v) != 0) return d;
    d.total = static_cast<ull>(v.f_blocks) * v.f_frsize;
    ull freeAll = static_cast<ull>(v.f_bfree) * v.f_frsize;
    d.avail = static_cast<ull>(v.f_bavail) * v.f_frsize;
    d.used = d.total - freeAll;
    ull denom = d.used + d.avail;                    // same formula as "df"
    d.percent = denom ? 100.0 * d.used / denom : 0.0;
    d.ok = true;
    return d;
}

static string getCpuModel() {
    string model = trim(runCommand("lscpu 2>/dev/null | grep -m1 'Model name' | cut -d: -f2"));
    if (!model.empty()) return model;
    ifstream f("/proc/cpuinfo");                     // fallback
    string line;
    while (getline(f, line)) {
        if (line.rfind("model name", 0) == 0) {
            size_t p = line.find(':');
            if (p != string::npos) return trim(line.substr(p + 1));
        }
    }
    return "Unknown CPU";
}

static string getDistroName() {
    ifstream f("/etc/os-release");
    string line;
    while (getline(f, line)) {
        if (line.rfind("PRETTY_NAME=", 0) == 0) {
            string v = line.substr(12);
            if (v.size() >= 2 && v.front() == '"') v = v.substr(1, v.size() - 2);
            return v;
        }
    }
    return "Unknown distribution";
}

static string getUserName() {
    struct passwd* pw = getpwuid(getuid());
    if (pw) return pw->pw_name;
    return trim(runCommand("whoami"));
}

// ============================================================================
//  MODULE 1 : SYSTEM INFORMATION AND MONITORING
// ============================================================================
static void moduleSystemInformation() {
    printHeader("SYSTEM INFORMATION");

    struct utsname u;
    bool haveUname = (uname(&u) == 0);
    struct sysinfo si;
    bool haveSysinfo = (sysinfo(&si) == 0);
    MemoryStats mem = getMemoryStats();
    DiskStats disk = getDiskStats("/");

    cout << left;
    cout << setw(22) << "Username:"         << getUserName() << " (UID " << getuid() << ")" << endl;
    if (haveUname) {
        cout << setw(22) << "Hostname:"         << u.nodename << endl;
        cout << setw(22) << "Operating System:" << u.sysname << " (kernel " << u.release << ", " << u.machine << ")" << endl;
    }
    cout << setw(22) << "Distribution:"     << getDistroName() << endl;
    cout << setw(22) << "Date and Time:"    << currentDateTime("%A, %d %B %Y  %H:%M:%S") << endl;
    cout << setw(22) << "CPU Information:"  << getCpuModel() << endl;
    cout << setw(22) << "CPU Cores (online):" << sysconf(_SC_NPROCESSORS_ONLN) << endl;
    if (mem.ok)
        cout << setw(22) << "Memory Usage:" << formatBytes(mem.used) << " used of "
             << formatBytes(mem.total) << "  " << usageBar(mem.percent, 20) << endl;
    if (disk.ok)
        cout << setw(22) << "Disk Usage (/):" << formatBytes(disk.used) << " used of "
             << formatBytes(disk.total) << "  " << usageBar(disk.percent, 20) << endl;
    if (haveSysinfo) {
        cout << setw(22) << "System Uptime:" << formatUptime(si.uptime) << endl;
        cout << setw(22) << "Load Average:" << fixed << setprecision(2)
             << si.loads[0] / 65536.0 << ", " << si.loads[1] / 65536.0 << ", "
             << si.loads[2] / 65536.0 << "  (1, 5, 15 min)" << endl;
        cout << setw(22) << "Running Processes:" << si.procs << endl;
    }
    cout << right;

    // Output of the standard Linux commands (collected through popen()).
    cout << "\n--- Memory details (free -h) ---\n" << runCommand("free -h");
    cout << "\n--- Disk details (df -h /) ---\n"   << runCommand("df -h /");
    cout << "\n--- Uptime (uptime) ---\n"          << runCommand("uptime");

    cout << "\nSystem information displayed successfully!" << endl;
    logOperation("Module 1: Displayed system information");
}

// ============================================================================
//  MODULE 2 : PROCESS MONITORING AND MANAGEMENT
// ============================================================================
static void displayRunningProcesses() {
    printHeader("RUNNING PROCESSES (top 20 by CPU usage)");
    string out = runCommand("ps -eo pid,ppid,user,stat,%cpu,%mem,comm --sort=-%cpu | head -n 21");
    if (out.empty()) {
        cout << "Error: unable to read the process list." << endl;
        logOperation("Module 2: Display running processes", false);
        return;
    }
    cout << out;
    cout << "\nTotal processes running: " << trim(runCommand("ps -e --no-headers | wc -l")) << endl;
    logOperation("Module 2: Displayed running processes");
}

static void searchProcessByName() {
    string name = promptLine("Enter process name: ");
    if (!isValidProcessName(name)) {
        cout << "Error: invalid process name. Use only letters, digits, '-', '_' or '.' (max 32 chars)." << endl;
        logOperation("Module 2: Invalid process name '" + name + "'", false);
        return;
    }
    string out = runCommand("pgrep -l -- '" + name + "'");
    if (trim(out).empty()) {
        cout << "\nProcess '" << name << "' not found! No running process matches this name." << endl;
        logOperation("Module 2: Search process '" + name + "' - not found", false);
        return;
    }
    cout << "\nProcess Found!" << endl;
    istringstream lines(out);
    string line;
    int count = 0;
    while (getline(lines, line)) {
        istringstream ls(line);
        string pid, pname;
        ls >> pid >> pname;
        cout << "Process ID: " << left << setw(8) << pid << right << " Name: " << pname << endl;
        ++count;
    }
    cout << "Total matching processes: " << count << endl;
    logOperation("Module 2: Search process '" + name + "' - " + to_string(count) + " found");
}

static void displayProcessIDs() {
    printHeader("PROCESS IDs");
    cout << "This toolkit  -> PID : " << getpid()  << endl;
    cout << "Parent shell  -> PPID: " << getppid() << endl;
    cout << "Process group -> PGID: " << getpgrp() << endl;
    cout << "Session       -> SID : " << getsid(0) << endl;
    cout << "\nProcess IDs of the processes in this terminal session:\n" << endl;
    cout << runCommand("ps -o pid,ppid,stat,comm -s " + to_string(getsid(0)));
    logOperation("Module 2: Displayed process IDs");
}

// Starts "sleep 300" so that termination can be demonstrated safely.
static void launchTestProcess() {
    cout << flush;
    pid_t pid = fork();
    if (pid < 0) {
        cout << "Error: fork() failed: " << strerror(errno) << endl;
        logOperation("Module 2: Launch test process", false);
        return;
    }
    if (pid == 0) {
        execlp("sleep", "sleep", "300", (char*)NULL);
        _exit(127);                                   // only reached if exec fails
    }
    g_testProcesses.push_back(pid);
    cout << "Test process 'sleep 300' started successfully." << endl;
    cout << "Process ID: " << pid << "  (you can now search for 'sleep' or terminate PID " << pid << ")" << endl;
    logOperation("Module 2: Launched test process sleep (PID " + to_string(pid) + ")");
}

static void terminateProcess() {
    int pid = promptInt("Enter the PID of the process to terminate: ", 1, INT_MAX);
    if (pid == 1) {
        cout << "Error: PID 1 (init/systemd) is critical and cannot be terminated." << endl;
        logOperation("Module 2: Refused to terminate PID 1", false);
        return;
    }
    if (pid == getpid()) {
        cout << "Error: this is the toolkit itself. Use option 9 in the main menu to exit." << endl;
        return;
    }
    // kill(pid, 0) sends no signal - it only checks whether the process exists.
    if (kill(pid, 0) == -1) {
        if (errno == ESRCH)
            cout << "Error: process with PID " << pid << " does not exist." << endl;
        else if (errno == EPERM)
            cout << "Error: permission denied - process " << pid
                 << " belongs to another user and cannot be terminated." << endl;
        else
            cout << "Error: " << strerror(errno) << endl;
        logOperation("Module 2: Terminate PID " + to_string(pid) + " - " + strerror(errno), false);
        return;
    }
    string pname = trim(runCommand("ps -o comm= -p " + to_string(pid)));
    cout << "Process " << pid << " (" << pname << ") found." << endl;
    if (!confirm("Are you sure you want to terminate it?")) {
        cout << "Termination cancelled." << endl;
        return;
    }
    if (kill(pid, SIGTERM) == -1) {
        cout << "Error: process cannot be terminated: " << strerror(errno) << endl;
        logOperation("Module 2: Terminate PID " + to_string(pid), false);
        return;
    }
    // If it is one of our own test processes, reap it (prevents a zombie).
    auto it = find(g_testProcesses.begin(), g_testProcesses.end(), pid);
    if (it != g_testProcesses.end()) {
        int status;
        waitpid(pid, &status, 0);
        g_testProcesses.erase(it);
        printExitStatus("Process", pid, status);
    } else {
        usleep(300000);
        if (kill(pid, 0) == 0 && confirm("Process is still running. Force kill with SIGKILL?")) {
            if (kill(pid, SIGKILL) == -1) {
                cout << "Error: SIGKILL failed: " << strerror(errno) << endl;
                logOperation("Module 2: SIGKILL PID " + to_string(pid), false);
                return;
            }
        }
    }
    cout << "Process " << pid << " (" << pname << ") terminated successfully (SIGTERM sent)." << endl;
    logOperation("Module 2: Terminated process " + pname + " (PID " + to_string(pid) + ")");
}

static void moduleProcessMonitoring() {
    printHeader("PROCESS MONITORING");
    cout << "1. Display Running Processes\n"
         << "2. Search for a Process\n"
         << "3. Display Process IDs\n"
         << "4. Terminate a Process\n"
         << "5. Launch a Test Process (sleep 300) for termination demo\n"
         << "6. Back to Main Menu\n" << endl;
    switch (promptInt("Enter choice: ", 1, 6)) {
        case 1: displayRunningProcesses(); break;
        case 2: searchProcessByName();     break;
        case 3: displayProcessIDs();       break;
        case 4: terminateProcess();        break;
        case 5: launchTestProcess();       break;
        default: break;
    }
}

// ============================================================================
//  MODULE 3 : FILE AND DIRECTORY MANAGEMENT
// ============================================================================
static void createFile() {
    string name;
    if (!promptSafePath("Enter file name: ", name)) return;
    // O_EXCL makes open() fail if the file already exists (duplicate name check).
    int fd = open(name.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (fd == -1) {
        if (errno == EEXIST)      cout << "Error: a file named '" << name << "' already exists! Duplicate names are not allowed." << endl;
        else if (errno == ENOENT) cout << "Error: the directory in path '" << name << "' does not exist." << endl;
        else                      cout << "Error: cannot create file: " << strerror(errno) << endl;
        logOperation("Module 3: Create file '" + name + "' - " + strerror(errno), false);
        return;
    }
    string text = promptLine("Enter text to write into the file (press Enter to leave it empty): ", true);
    if (!text.empty()) {
        text += "\n";
        if (write(fd, text.c_str(), text.size()) < 0)
            cout << "Warning: could not write content: " << strerror(errno) << endl;
    }
    close(fd);
    cout << "\nFile created successfully!" << endl;
    logOperation("Module 3: Created file '" + name + "'");
}

static void createDirectory() {
    string name;
    if (!promptSafePath("Enter directory name: ", name)) return;
    if (mkdir(name.c_str(), 0755) == -1) {
        if (errno == EEXIST) cout << "Error: '" << name << "' already exists!" << endl;
        else                 cout << "Error: cannot create directory: " << strerror(errno) << endl;
        logOperation("Module 3: Create directory '" + name + "' - " + strerror(errno), false);
        return;
    }
    cout << "\nDirectory created successfully!" << endl;
    logOperation("Module 3: Created directory '" + name + "'");
}

static void listDirectory() {
    string dirName = promptLine("Enter directory to list (. for current): ");
    string reason;
    if (!isSafePath(dirName, reason)) { cout << "Error: " << reason << endl; return; }
    DIR* dir = opendir(dirName.c_str());
    if (!dir) {
        cout << "Error: cannot open directory '" << dirName << "': " << strerror(errno) << endl;
        logOperation("Module 3: List directory '" + dirName + "'", false);
        return;
    }
    vector<string> names;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string n = entry->d_name;
        if (n != "." && n != "..") names.push_back(n);
    }
    closedir(dir);
    sort(names.begin(), names.end());

    cout << "\nContents of '" << dirName << "':\n" << endl;
    cout << left << setw(7) << "TYPE" << setw(13) << "PERMISSIONS" << setw(12) << "SIZE" << "NAME" << endl;
    cout << string(50, '-') << endl;
    for (const string& n : names) {
        struct stat st;
        string full = dirName + "/" + n;
        if (lstat(full.c_str(), &st) != 0) continue;
        string type = S_ISDIR(st.st_mode) ? "[DIR]" : (S_ISLNK(st.st_mode) ? "[LNK]" : "[FILE]");
        cout << setw(7) << type << setw(13) << permissionString(st.st_mode)
             << setw(12) << formatBytes(st.st_size) << n << (S_ISDIR(st.st_mode) ? "/" : "") << endl;
    }
    cout << right << "\nTotal entries: " << names.size() << endl;
    logOperation("Module 3: Listed directory '" + dirName + "'");
}

static void copyFile() {
    string src, dst;
    if (!promptSafePath("Enter source file name: ", src)) return;
    struct stat st;
    if (stat(src.c_str(), &st) != 0) {
        cout << "Error: source file '" << src << "' does not exist!" << endl;
        logOperation("Module 3: Copy '" + src + "' - source missing", false);
        return;
    }
    if (!S_ISREG(st.st_mode)) { cout << "Error: '" << src << "' is not a regular file." << endl; return; }
    if (!promptSafePath("Enter destination file name: ", dst)) return;
    struct stat dst_st;
    if (stat(dst.c_str(), &dst_st) == 0) {
        if (S_ISDIR(dst_st.st_mode)) {                     // copy INTO a directory
            string base = src.substr(src.find_last_of('/') + 1);
            dst += "/" + base;
        }
        if (stat(dst.c_str(), &dst_st) == 0) {
            cout << "Error: destination '" << dst << "' already exists!" << endl;
            if (!confirm("Overwrite it?")) { cout << "Copy cancelled." << endl; return; }
        }
    }
    string err;
    if (!copyFileRaw(src, dst, err)) {
        cout << "Error: copy failed: " << err << endl;
        logOperation("Module 3: Copy '" + src + "' -> '" + dst + "'", false);
        return;
    }
    cout << "\nFile copied successfully! (" << src << " -> " << dst << ", "
         << formatBytes(st.st_size) << ")" << endl;
    logOperation("Module 3: Copied '" + src + "' -> '" + dst + "'");
}

static void renameFile() {
    string src, dst;
    if (!promptSafePath("Enter current file name: ", src)) return;
    if (access(src.c_str(), F_OK) != 0) {
        cout << "Error: file '" << src << "' does not exist!" << endl;
        logOperation("Module 3: Rename '" + src + "' - missing", false);
        return;
    }
    if (!promptSafePath("Enter new name / destination path: ", dst)) return;
    if (access(dst.c_str(), F_OK) == 0) {
        cout << "Error: '" << dst << "' already exists! Choose a different name." << endl;
        logOperation("Module 3: Rename '" + src + "' -> '" + dst + "' - duplicate", false);
        return;
    }
    if (rename(src.c_str(), dst.c_str()) != 0) {
        cout << "Error: rename/move failed: " << strerror(errno) << endl;
        logOperation("Module 3: Rename '" + src + "'", false);
        return;
    }
    cout << "\nFile renamed/moved successfully! (" << src << " -> " << dst << ")" << endl;
    logOperation("Module 3: Renamed/moved '" + src + "' -> '" + dst + "'");
}

static void deleteFile() {
    string name;
    if (!promptSafePath("Enter file name to delete: ", name)) return;
    struct stat st;
    if (lstat(name.c_str(), &st) != 0) {
        cout << "Error: file '" << name << "' does not exist!" << endl;
        logOperation("Module 3: Delete '" + name + "' - missing", false);
        return;
    }
    bool isDir = S_ISDIR(st.st_mode);
    if (!confirm(string("Delete ") + (isDir ? "directory '" : "file '") + name + "'?")) {
        cout << "Delete cancelled." << endl;
        return;
    }
    int rc = isDir ? rmdir(name.c_str()) : unlink(name.c_str());
    if (rc != 0) {
        if (isDir && (errno == ENOTEMPTY || errno == EEXIST))
            cout << "Error: directory is not empty. Delete its files first." << endl;
        else
            cout << "Error: delete failed: " << strerror(errno) << endl;
        logOperation("Module 3: Delete '" + name + "'", false);
        return;
    }
    cout << "\n" << (isDir ? "Directory" : "File") << " deleted successfully!" << endl;
    logOperation("Module 3: Deleted '" + name + "'");
}

static void displayFileInfo() {
    string name;
    if (!promptSafePath("Enter file name: ", name)) return;
    struct stat st;
    if (stat(name.c_str(), &st) != 0) {
        cout << "Error: file '" << name << "' does not exist!" << endl;
        logOperation("Module 3: File info '" + name + "' - missing", false);
        return;
    }
    struct passwd* pw = getpwuid(st.st_uid);
    struct group*  gr = getgrgid(st.st_gid);
    auto fmtTime = [](time_t t) {
        char buf[64];
        struct tm lt;
        localtime_r(&t, &lt);
        strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &lt);
        return string(buf);
    };
    printHeader("FILE INFORMATION");
    cout << left;
    cout << setw(18) << "File name:"     << name << endl;
    cout << setw(18) << "Type:"          << fileTypeString(st.st_mode) << endl;
    cout << setw(18) << "Size:"          << st.st_size << " bytes (" << formatBytes(st.st_size) << ")" << endl;
    cout << setw(18) << "Permissions:"   << octalString(st.st_mode) << " (" << permissionString(st.st_mode) << ")" << endl;
    cout << setw(18) << "Owner:"         << (pw ? pw->pw_name : to_string(st.st_uid)) << endl;
    cout << setw(18) << "Group:"         << (gr ? gr->gr_name : to_string(st.st_gid)) << endl;
    cout << setw(18) << "Inode:"         << st.st_ino << endl;
    cout << setw(18) << "Hard links:"    << st.st_nlink << endl;
    cout << setw(18) << "Last access:"   << fmtTime(st.st_atime) << endl;
    cout << setw(18) << "Last modified:" << fmtTime(st.st_mtime) << endl;
    cout << setw(18) << "Last change:"   << fmtTime(st.st_ctime) << endl;
    cout << right << "\nFile information displayed successfully!" << endl;
    logOperation("Module 3: Displayed info of '" + name + "'");
}

static void moduleFileManagement() {
    printHeader("FILE MANAGEMENT");
    cout << "1. Create File\n"
         << "2. Create Directory\n"
         << "3. Copy File\n"
         << "4. Rename / Move File\n"
         << "5. Delete File\n"
         << "6. List Files\n"
         << "7. Display File Information\n"
         << "8. Back to Main Menu\n" << endl;
    switch (promptInt("Enter choice: ", 1, 8)) {
        case 1: createFile();      break;
        case 2: createDirectory(); break;
        case 3: copyFile();        break;
        case 4: renameFile();      break;
        case 5: deleteFile();      break;
        case 6: listDirectory();   break;
        case 7: displayFileInfo(); break;
        default: break;
    }
}

// ============================================================================
//  MODULE 4 : PROCESS CREATION USING fork()
// ============================================================================

// Work done by each child - every child performs a DIFFERENT task.
static void childTask(int childNo) {
    usleep(250000 * childNo);         // stagger children so the output is readable
    cout << "Child " << childNo << " PID: " << getpid() << "  (Parent PID: " << getppid() << ")" << endl;
    switch (childNo) {
        case 1: {                     // Task 1: sum of 1..1,000,000
            long long sum = 0;
            for (int i = 1; i <= 1000000; ++i) sum += i;
            cout << "Child 1: Task = sum of numbers 1..1,000,000 -> " << sum << endl;
            break;
        }
        case 2: {                     // Task 2: factorial of 15
            unsigned long long f = 1;
            for (int i = 2; i <= 15; ++i) f *= i;
            cout << "Child 2: Task = factorial of 15 -> " << f << endl;
            break;
        }
        case 3: {                     // Task 3: count prime numbers below 50,000
            int count = 0;
            for (int n = 2; n < 50000; ++n) {
                bool prime = true;
                for (int d = 2; d * d <= n; ++d) if (n % d == 0) { prime = false; break; }
                if (prime) ++count;
            }
            cout << "Child 3: Task = count primes below 50,000 -> " << count << endl;
            break;
        }
        case 4: {                     // Task 4: 40th Fibonacci number
            ull a = 0, b = 1;
            for (int i = 0; i < 40; ++i) { ull t = a + b; a = b; b = t; }
            cout << "Child 4: Task = 40th Fibonacci number -> " << a << endl;
            break;
        }
        default: {                    // Task 5: count entries in the project directory
            int count = 0;
            DIR* d = opendir(".");
            if (d) { while (readdir(d)) ++count; closedir(d); }
            cout << "Child " << childNo << ": Task = count directory entries -> " << count << endl;
        }
    }
    cout << "Child " << childNo << ": Task completed.\n" << endl;
    exit(0);
}

static void moduleProcessCreation() {
    printHeader("PROCESS CREATION");
    int n = promptInt("How many child processes do you want to create? (2-5): ", 2, 5);
    cout << "\nCreating child processes...\n" << endl;
    cout << "Parent PID: " << getpid() << "\n" << endl;

    vector<pid_t> children;
    for (int i = 1; i <= n; ++i) {
        cout << flush;                       // flush BEFORE fork() so output is not duplicated
        pid_t pid = fork();
        if (pid < 0) {                       // fork() failed
            cout << "Error: fork() failed for child " << i << ": " << strerror(errno) << endl;
            logOperation("Module 4: fork() child " + to_string(i), false);
            break;
        }
        if (pid == 0) childTask(i);          // CHILD: never returns (calls exit)
        children.push_back(pid);             // PARENT: remember the child's PID
        cout << "Parent: fork() returned " << pid << " -> Child " << i << " created." << endl;
    }

    // The PARENT performs a different task while the children are running.
    long long evenSum = 0;
    for (int i = 0; i <= 100; i += 2) evenSum += i;
    cout << "Parent: (own task) sum of even numbers 0..100 = " << evenSum << endl;
    cout << "Parent: waiting for all children to finish...\n" << endl;

    // Wait for each child individually and report its completion.
    for (size_t i = 0; i < children.size(); ++i) {
        int status;
        if (waitpid(children[i], &status, 0) == -1) {
            cout << "Error: waitpid() failed: " << strerror(errno) << endl;
            continue;
        }
        printExitStatus("Parent: Child " + to_string(i + 1), children[i], status);
    }
    if (children.size() == 2)
        cout << "\nParent: Both child processes completed." << endl;
    else
        cout << "\nParent: All " << children.size() << " child processes completed." << endl;
    logOperation("Module 4: Created " + to_string(children.size()) + " child processes with fork()");
}

// ============================================================================
//  MODULE 5 : PROCESS EXECUTION USING exec()
// ============================================================================
enum ExecMethod { USE_EXECL, USE_EXECLP, USE_EXECV, USE_EXECVP };

static void printExecExplanation() {
    cout << "\n*** WHY statements after a successful exec() do NOT execute ***\n"
         << "exec() replaces the ENTIRE memory image of the calling process (code,\n"
         << "data, heap and stack) with the new program. The PID stays the same, but\n"
         << "the old program's instructions - including every statement written after\n"
         << "the exec() call - no longer exist in memory. Therefore a successful exec()\n"
         << "never returns. exec() returns -1 ONLY when it fails, which is the only case\n"
         << "in which the code after it runs (we use that code for error handling)." << endl;
}

// fork() a child, replace it with another program using the chosen exec()
// variant, and let the parent wait for it.
// For execl/execlp the argument list must be 1-3 items (argv[0] + up to 2 args).
static void runProgramWithExec(ExecMethod method, const string& path,
                               const vector<string>& args, const string& description) {
    static const char* names[] = {"execl()", "execlp()", "execv()", "execvp()"};
    printHeader("PROCESS EXECUTION");
    cout << "Before exec() call" << endl;
    cout << "Parent PID      : " << getpid() << endl;
    cout << "Program to run  : " << description << endl;
    cout << "exec() variant  : " << names[method] << "\n" << endl;

    // Build a NULL-terminated argv array for execv()/execvp().
    vector<char*> argv;
    for (const string& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);

    cout << flush;
    pid_t pid = fork();
    if (pid < 0) {
        cout << "Error: fork() failed: " << strerror(errno) << endl;
        logOperation("Module 5: fork() before exec", false);
        return;
    }
    if (pid == 0) {
        // ------------------------- CHILD -------------------------
        cout << "Child (PID " << getpid() << "): Executing another program...\n" << endl;
        const char* a0 = args.size() > 0 ? args[0].c_str() : path.c_str();
        const char* a1 = args.size() > 1 ? args[1].c_str() : nullptr;
        const char* a2 = args.size() > 2 ? args[2].c_str() : nullptr;
        switch (method) {
            case USE_EXECL:  execl(path.c_str(),  a0, a1, a2, (char*)NULL); break;
            case USE_EXECLP: execlp(path.c_str(), a0, a1, a2, (char*)NULL); break;
            case USE_EXECV:  execv(path.c_str(),  argv.data());             break;
            case USE_EXECVP: execvp(path.c_str(), argv.data());             break;
        }
        // ---- The lines below run ONLY if exec() FAILED ----
        int err = errno;
        cout << "[After exec] This statement is executing, which means exec() FAILED!" << endl;
        cout << "Error: could not execute '" << path << "': " << strerror(err) << endl;
        exit(1);                                    // report failure to the parent
    }

    // ------------------------- PARENT -------------------------
    int status;
    waitpid(pid, &status, 0);
    cout << endl;
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        cout << "Execution completed." << endl;
        logOperation("Module 5: Executed '" + description + "' with " + names[method]);
    } else {
        cout << "Execution FAILED." << endl;
        logOperation("Module 5: Execute '" + description + "' with " + names[method], false);
    }
    printExitStatus("Child", pid, status);
    printExecExplanation();
}

static void moduleProcessExecution() {
    printHeader("PROCESS EXECUTION MENU");
    cout << "1. execl()  - run /bin/echo (prints a greeting)\n"
         << "2. execlp() - run 'ls -l' (program found through PATH)\n"
         << "3. execv()  - run /bin/date with an argument vector\n"
         << "4. execv()  - run the separate program ./helper (helper.cpp)\n"
         << "5. execvp() - run a command of your choice\n"
         << "6. Demonstrate exec() FAILURE (program does not exist)\n"
         << "7. Back to Main Menu\n" << endl;
    switch (promptInt("Enter choice: ", 1, 7)) {
        case 1:
            runProgramWithExec(USE_EXECL, "/bin/echo", {"echo", "Hello from the executed program!"},
                               "/bin/echo \"Hello from the executed program!\"");
            break;
        case 2:
            runProgramWithExec(USE_EXECLP, "ls", {"ls", "-l"}, "ls -l");
            break;
        case 3:
            runProgramWithExec(USE_EXECV, "/bin/date", {"date", "+Today is %A, %d %B %Y - time %H:%M:%S"},
                               "/bin/date with a custom format");
            break;
        case 4:
            runProgramWithExec(USE_EXECV, HELPER_PROG, {"helper"}, "./helper (separate C++ program)");
            break;
        case 5: {
            string line = promptLine("Enter command (e.g. 'whoami' or 'ls -a'): ");
            istringstream iss(line);
            vector<string> tokens;
            string t;
            while (iss >> t) tokens.push_back(t);
            const vector<string> blocked = {"rm", "shutdown", "reboot", "halt", "poweroff", "mkfs", "dd", "sudo", "su"};
            if (find(blocked.begin(), blocked.end(), tokens[0]) != blocked.end()) {
                cout << "Error: the command '" << tokens[0] << "' is blocked for safety." << endl;
                logOperation("Module 5: Blocked command '" + tokens[0] + "'", false);
                break;
            }
            runProgramWithExec(USE_EXECVP, tokens[0], tokens, line);
            break;
        }
        case 6:
            runProgramWithExec(USE_EXECL, "/bin/this_program_does_not_exist",
                               {"this_program_does_not_exist"}, "/bin/this_program_does_not_exist");
            break;
        default: break;
    }
}

// ============================================================================
//  MODULE 6 : PROCESS TERMINATION AND SYNCHRONIZATION
// ============================================================================

// wait() returns ANY child; skip test processes from Module 2 if they appear.
static pid_t waitForAnyChild(int& status) {
    while (true) {
        pid_t w = wait(&status);
        auto it = find(g_testProcesses.begin(), g_testProcesses.end(), w);
        if (w != -1 && it != g_testProcesses.end()) { g_testProcesses.erase(it); continue; }
        return w;
    }
}

// Demo 1: exit(0) vs exit(1), collected with wait().
static void demoExitAndWait() {
    printHeader("exit(0) AND exit(1) WITH wait()");
    cout << "Parent PID: " << getpid() << "\n" << endl;

    // ---- Child A: successful task -> exit(0) ----
    cout << flush;
    pid_t a = fork();
    if (a < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; return; }
    if (a == 0) {
        cout << "Child A (PID " << getpid() << "): task finished successfully -> calling exit(0)" << endl;
        exit(0);
    }
    int status;
    pid_t w = waitForAnyChild(status);
    cout << "Parent: wait() returned PID " << w << endl;
    if (WIFEXITED(status))
        cout << "Parent: Child A exit status = " << WEXITSTATUS(status) << "  -> SUCCESS\n" << endl;

    // ---- Child B: failing task -> exit(1) ----
    cout << flush;
    pid_t b = fork();
    if (b < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; return; }
    if (b == 0) {
        int fd = open("file_that_does_not_exist.txt", O_RDONLY);   // a real failing operation
        if (fd == -1) {
            cout << "Child B (PID " << getpid() << "): open() failed (" << strerror(errno)
                 << ") -> calling exit(1)" << endl;
            exit(1);
        }
        close(fd);
        exit(0);
    }
    w = waitForAnyChild(status);
    cout << "Parent: wait() returned PID " << w << endl;
    if (WIFEXITED(status))
        cout << "Parent: Child B exit status = " << WEXITSTATUS(status) << "  -> FAILURE" << endl;

    cout << "\nConclusion: exit(0) means normal/successful termination, while a non-zero\n"
         << "value such as exit(1) reports an error. The parent reads it with WEXITSTATUS()." << endl;
    logOperation("Module 6: Demonstrated exit(0)/exit(1) with wait()");
}

// Demo 2: parent waits for the child using waitpid() and reads its exit status.
static void demoSynchronization() {
    printHeader("PROCESS SYNCHRONIZATION");
    int code = promptInt("Enter the exit status the child should return (0-255): ", 0, 255);
    cout << endl;
    cout << flush;
    pid_t pid = fork();
    if (pid < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; return; }
    if (pid == 0) {
        usleep(200000);                               // let the parent print first
        cout << "Child (PID " << getpid() << "): Performing task..." << endl;
        long long total = 0;
        for (int i = 1; i <= 5; ++i) {
            total += i * i;
            cout << "Child: step " << i << "/5 (running total of squares = " << total << ")" << endl;
            usleep(200000);
        }
        cout << "Child: Task completed." << endl;
        cout << "Child: Terminating with exit(" << code << ")." << endl;
        exit(code);
    }
    cout << "Parent (PID " << getpid() << "): Waiting for child " << pid << " using waitpid()...\n" << endl;
    int status;
    pid_t r = waitpid(pid, &status, 0);              // BLOCKS until this child ends
    if (r == -1) { cout << "Error: waitpid() failed: " << strerror(errno) << endl; return; }
    cout << "\nParent: Child process finished." << endl;
    if (WIFEXITED(status)) cout << "Child Exit Status: " << WEXITSTATUS(status) << endl;
    else printExitStatus("Child", pid, status);
    logOperation("Module 6: Parent-child synchronization with waitpid(), status " + to_string(code));
}

// Demo 3: ORPHAN process - the parent exits before its child.
static void demoOrphan() {
    printHeader("ORPHAN PROCESS DEMONSTRATION");
    cout << "Toolkit PID: " << getpid() << "\n" << endl;
    int fds[2];
    if (pipe(fds) == -1) { cout << "Error: pipe() failed: " << strerror(errno) << endl; return; }

    cout << flush;
    pid_t parent = fork();                            // this process will be the short-lived parent
    if (parent < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; return; }
    if (parent == 0) {
        close(fds[0]);
        pid_t child = fork();
        if (child < 0) { cout << "Error: fork() failed" << endl; exit(1); }
        if (child == 0) {
            close(fds[1]);
            cout << "Child  (PID " << getpid() << "): started. My parent is PID " << getppid() << endl;
            sleep(1);                                 // parent exits during this sleep
            pid_t newParent = getppid();
            ifstream comm("/proc/" + to_string(newParent) + "/comm");
            string pname;
            getline(comm, pname);
            cout << "Child  (PID " << getpid() << "): my original parent has exited." << endl;
            cout << "Child  (PID " << getpid() << "): my NEW parent is PID " << newParent
                 << " (" << pname << ") -> I am an ORPHAN adopted by init/systemd." << endl;
            sleep(2);                                 // stay alive so ps can show the new PPID
            exit(0);                                  // init/systemd will reap this process
        }
        if (write(fds[1], &child, sizeof child) < 0) { /* ignore */ }
        close(fds[1]);
        usleep(300000);
        cout << "Parent (PID " << getpid() << "): created child " << child
             << " and now EXITS without waiting for it." << endl;
        exit(0);
    }
    close(fds[1]);
    pid_t orphan = -1;
    if (read(fds[0], &orphan, sizeof orphan) <= 0) orphan = -1;
    close(fds[0]);
    int status;
    waitpid(parent, &status, 0);                      // reap the short-lived parent
    cout << "Toolkit: parent process " << parent << " has terminated.\n" << endl;
    usleep(1300000);                                  // let the orphan report its new parent
    if (orphan > 0) {
        cout << "\nToolkit: process table entry of the orphan (note its PPID):" << endl;
        cout << runCommand("ps -o pid,ppid,stat,comm -p " + to_string(orphan));
    }
    sleep(2);                                         // give the orphan time to finish
    cout << "\nAn ORPHAN is a process whose parent terminated first. The kernel re-parents\n"
         << "it to init/systemd (or a 'subreaper'), which will wait() for it so that it\n"
         << "does not stay in the process table after it terminates." << endl;
    logOperation("Module 6: Demonstrated orphan process");
}

// Demo 4: ZOMBIE process - the child exits but the parent has not called wait().
static void demoZombie() {
    printHeader("ZOMBIE PROCESS DEMONSTRATION");
    cout << flush;
    pid_t pid = fork();
    if (pid < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; return; }
    if (pid == 0) {
        cout << "Child (PID " << getpid() << "): finishing immediately with exit(0)." << endl;
        exit(0);
    }
    cout << "Parent (PID " << getpid() << "): NOT calling wait() for 3 seconds..." << endl;
    sleep(3);
    string state = procStatusField(pid, "State");
    cout << "\nProcess table entry of the child while the parent is not waiting:" << endl;
    cout << runCommand("ps -o pid,ppid,stat,comm -p " + to_string(pid));
    cout << "/proc/" << pid << "/status -> State: " << state << endl;
    if (!state.empty() && state[0] == 'Z')
        cout << "=> The child is a ZOMBIE (STAT 'Z' / <defunct>): it has terminated but its\n"
             << "   exit status is still stored in the process table." << endl;

    int status;
    waitpid(pid, &status, 0);                         // reap the zombie
    cout << "\nParent: called waitpid() -> zombie reaped." << endl;
    printExitStatus("Child", pid, status);
    if (kill(pid, 0) == -1 && errno == ESRCH)
        cout << "Process " << pid << " no longer exists in the process table." << endl;
    logOperation("Module 6: Demonstrated zombie process");
}

static void explainTermination() {
    printHeader("NORMAL vs ORPHAN vs ZOMBIE PROCESSES");
    cout << "1) NORMAL TERMINATION\n"
         << "   The child finishes (return from main or exit(status)), the parent calls\n"
         << "   wait()/waitpid(), receives the exit status and the kernel removes the\n"
         << "   child's entry from the process table. Nothing is left behind.\n\n"
         << "2) ORPHAN PROCESS\n"
         << "   The PARENT terminates while the child is still running. The child keeps\n"
         << "   running and is adopted by init/systemd (PID 1) or a subreaper, which will\n"
         << "   reap it later. Orphans are normal and harmless.\n\n"
         << "3) ZOMBIE PROCESS (defunct)\n"
         << "   The CHILD has terminated but the parent has NOT yet called wait(). The\n"
         << "   child uses no CPU or memory, but its PID and exit status remain in the\n"
         << "   process table (STAT 'Z'). Many zombies can exhaust the PID table, so a\n"
         << "   parent must always wait() for its children.\n\n"
         << "   +--------------+--------------------+----------------------------------+\n"
         << "   | Type         | Who ends first     | Result                           |\n"
         << "   +--------------+--------------------+----------------------------------+\n"
         << "   | Normal       | Child, then wait() | Entry removed, status collected   |\n"
         << "   | Orphan       | Parent             | Child adopted by init/systemd     |\n"
         << "   | Zombie       | Child, no wait()   | Entry stays until parent waits    |\n"
         << "   +--------------+--------------------+----------------------------------+" << endl;
    logOperation("Module 6: Displayed termination explanation");
}

static void moduleTerminationSync() {
    printHeader("PROCESS TERMINATION AND SYNCHRONIZATION");
    cout << "1. exit(0) and exit(1) with wait()\n"
         << "2. Parent waits for child with waitpid() (exit status)\n"
         << "3. Orphan Process Demonstration\n"
         << "4. Zombie Process Demonstration\n"
         << "5. Explain Normal vs Orphan vs Zombie\n"
         << "6. Back to Main Menu\n" << endl;
    switch (promptInt("Enter choice: ", 1, 6)) {
        case 1: demoExitAndWait();     break;
        case 2: demoSynchronization(); break;
        case 3: demoOrphan();          break;
        case 4: demoZombie();          break;
        case 5: explainTermination();  break;
        default: break;
    }
}

// ============================================================================
//  MODULE 7 : FILE PERMISSIONS MANAGEMENT
// ============================================================================

// Ask for an existing file inside the project directory and stat() it.
static bool promptExistingFile(string& name, struct stat& st) {
    if (!promptSafePath("Enter file name: ", name)) return false;
    if (stat(name.c_str(), &st) != 0) {
        cout << "Error: file '" << name << "' does not exist!" << endl;
        logOperation("Module 7: '" + name + "' not found", false);
        return false;
    }
    return true;
}

// Apply a numeric mode with chmod() and report the result.
static bool applyPermissions(const string& name, mode_t mode) {
    if (chmod(name.c_str(), mode) != 0) {
        cout << "Error: permission change failed: " << strerror(errno) << endl;
        logOperation("Module 7: chmod " + octalString(mode) + " '" + name + "'", false);
        return false;
    }
    struct stat st;
    stat(name.c_str(), &st);
    cout << "\nPermissions updated successfully!" << endl;
    cout << "New Permissions: " << octalString(st.st_mode) << " (" << permissionString(st.st_mode) << ")" << endl;
    logOperation("Module 7: chmod " + octalString(mode) + " '" + name + "'");
    return true;
}

static void displayPermissions() {
    string name; struct stat st;
    if (!promptExistingFile(name, st)) return;
    cout << "\nCurrent Permissions: " << octalString(st.st_mode)
         << " (" << permissionString(st.st_mode) << ")" << endl;
    cout << "\nOutput of 'stat':" << endl;
    cout << runCommand("stat -c '  %n  ->  %a  %A  owner=%U  group=%G' -- '" + name + "' 2>&1");
    logOperation("Module 7: Displayed permissions of '" + name + "'");
}

static void changePermissions() {
    string name; struct stat st;
    if (!promptExistingFile(name, st)) return;
    cout << "\nCurrent Permissions: " << octalString(st.st_mode) << " (" << permissionString(st.st_mode) << ")" << endl;
    string p;
    while (true) {
        p = promptLine("Enter new permissions (3 octal digits, e.g. 755): ");
        bool ok = p.size() == 3 && all_of(p.begin(), p.end(), [](char c) { return c >= '0' && c <= '7'; });
        if (ok) break;
        cout << "  [!] Invalid permission value. Use exactly three digits from 0 to 7." << endl;
    }
    applyPermissions(name, static_cast<mode_t>(strtol(p.c_str(), nullptr, 8)));
}

static void applyPresetPermissions() {
    string name; struct stat st;
    if (!promptExistingFile(name, st)) return;
    cout << "\nCurrent Permissions: " << octalString(st.st_mode) << " (" << permissionString(st.st_mode) << ")\n" << endl;
    cout << "1. 755  (rwxr-xr-x) - owner full; group/others read+execute (programs, scripts)\n"
         << "2. 644  (rw-r--r--) - owner read+write; everyone else read only (documents)\n"
         << "3. 700  (rwx------) - only the owner can do anything (private files)\n" << endl;
    int c = promptInt("Select permission preset: ", 1, 3);
    mode_t modes[] = {0755, 0644, 0700};
    applyPermissions(name, modes[c - 1]);
}

static void explainPermissions() {
    printHeader("READ / WRITE / EXECUTE PERMISSIONS");
    cout << "Every file has three permission sets: OWNER (u), GROUP (g) and OTHERS (o).\n\n"
         << "  r  Read    (4) : files - view the contents | directories - list entries\n"
         << "  w  Write   (2) : files - modify/truncate   | directories - create/delete entries\n"
         << "  x  Execute (1) : files - run as a program  | directories - enter (cd) / access\n\n"
         << "Each octal digit is the SUM of its permissions:  7=rwx 6=rw- 5=r-x 4=r-- 0=---\n\n"
         << "  755 = rwx r-x r-x   owner all, others read & execute\n"
         << "  644 = rw- r-- r--   owner read & write, others read only\n"
         << "  700 = rwx --- ---   owner only\n\n"
         << "Permissions are changed with chmod() (command: chmod 755 file) and\n"
         << "displayed with stat() (command: stat file / ls -l)." << endl;
    logOperation("Module 7: Displayed permission explanation");
}

// FEATURE 5 - Permission Analyzer (also reachable from option 8).
static void permissionAnalyzer() {
    printHeader("PERMISSION ANALYZER");
    string name; struct stat st;
    if (!promptExistingFile(name, st)) return;
    mode_t m = st.st_mode;
    struct passwd* pw = getpwuid(st.st_uid);
    struct group*  gr = getgrgid(st.st_gid);
    cout << "\nFile: " << name << "   Mode: " << octalString(m) << " (" << permissionString(m) << ")" << endl;
    cout << "Owner: " << (pw ? pw->pw_name : "?") << "   Group: " << (gr ? gr->gr_name : "?") << "\n" << endl;
    auto yn = [](bool b) { return b ? "YES" : "no "; };
    cout << "+----------+--------+---------+---------+" << endl;
    cout << "| Class    | Read   | Write   | Execute |" << endl;
    cout << "+----------+--------+---------+---------+" << endl;
    cout << "| Owner    |  " << yn(m & S_IRUSR) << "   |  " << yn(m & S_IWUSR) << "    |  " << yn(m & S_IXUSR) << "    |" << endl;
    cout << "| Group    |  " << yn(m & S_IRGRP) << "   |  " << yn(m & S_IWGRP) << "    |  " << yn(m & S_IXGRP) << "    |" << endl;
    cout << "| Others   |  " << yn(m & S_IROTH) << "   |  " << yn(m & S_IWOTH) << "    |  " << yn(m & S_IXOTH) << "    |" << endl;
    cout << "+----------+--------+---------+---------+" << endl;
    if (m & S_IWOTH) cout << "WARNING: the file is world-writable - anyone can modify it!" << endl;
    if ((m & 0777) == 0700 || (m & 0077) == 0) cout << "Note: the file is private to its owner." << endl;
    cout << "\nAccess check for YOU (access()): "
         << "read=" << (access(name.c_str(), R_OK) == 0 ? "allowed" : "denied") << ", "
         << "write=" << (access(name.c_str(), W_OK) == 0 ? "allowed" : "denied") << ", "
         << "execute=" << (access(name.c_str(), X_OK) == 0 ? "allowed" : "denied") << endl;
    logOperation("Permission Analyzer: '" + name + "'");
}

static void modulePermissions() {
    printHeader("FILE PERMISSIONS");
    cout << "1. Display Current Permissions\n"
         << "2. Change Permissions (enter octal value)\n"
         << "3. Apply Preset Permissions (755 / 644 / 700)\n"
         << "4. Explain Read, Write and Execute\n"
         << "5. Permission Analyzer\n"
         << "6. Back to Main Menu\n" << endl;
    switch (promptInt("Enter choice: ", 1, 6)) {
        case 1: displayPermissions();     break;
        case 2: changePermissions();      break;
        case 3: applyPresetPermissions(); break;
        case 4: explainPermissions();     break;
        case 5: permissionAnalyzer();     break;
        default: break;
    }
}

// ============================================================================
//  OPTION 8 : ADVANCED FEATURES
// ============================================================================

// FEATURE 1 - System Health Report (displayed and saved to reports/).
static void systemHealthReport() {
    printHeader("SYSTEM HEALTH REPORT");
    struct sysinfo si;
    sysinfo(&si);
    struct utsname u;
    uname(&u);
    MemoryStats mem = getMemoryStats();
    DiskStats disk = getDiskStats("/");
    double load1 = si.loads[0] / 65536.0;
    long cores = sysconf(_SC_NPROCESSORS_ONLN);

    auto status = [](double v, double warn) { return v >= warn ? "WARNING" : "OK"; };
    ostringstream r;
    r << "==================================================\n"
      << "          SYSTEM HEALTH REPORT\n"
      << "==================================================\n"
      << "Generated : " << currentDateTime() << "\n"
      << "Host      : " << u.nodename << "  (" << getDistroName() << ")\n"
      << "User      : " << getUserName() << "\n"
      << "--------------------------------------------------\n"
      << "CPU       : " << getCpuModel() << "\n"
      << "Cores     : " << cores << "\n"
      << "Load avg  : " << fixed << setprecision(2) << load1 << " (1 min)  -> "
      << status(load1, cores) << "\n"
      << "Memory    : " << formatBytes(mem.used) << " / " << formatBytes(mem.total)
      << "  " << usageBar(mem.percent, 20) << "  -> " << status(mem.percent, 80) << "\n"
      << "Disk (/)  : " << formatBytes(disk.used) << " / " << formatBytes(disk.total)
      << "  " << usageBar(disk.percent, 20) << "  -> " << status(disk.percent, 80) << "\n"
      << "Uptime    : " << formatUptime(si.uptime) << "\n"
      << "Processes : " << si.procs << "\n"
      << "--------------------------------------------------\n"
      << "Overall   : "
      << ((mem.percent >= 80 || disk.percent >= 80 || load1 >= cores) ? "ATTENTION NEEDED" : "HEALTHY") << "\n"
      << "==================================================\n";
    cout << r.str();

    mkdir(REPORT_DIR.c_str(), 0755);
    string file = REPORT_DIR + "/health_report_" + currentDateTime("%Y%m%d_%H%M%S") + ".txt";
    ofstream out(file);
    if (out) {
        out << r.str();
        cout << "\nReport saved to: " << file << endl;
        logOperation("Advanced: System health report saved to " + file);
    } else {
        cout << "\nError: could not save the report: " << strerror(errno) << endl;
        logOperation("Advanced: Save system health report", false);
    }
}

// FEATURE 2 - Automatic Backup of selected files into backup/.
static string backupOneFile(const string& name, bool& ok) {
    ok = false;
    string reason;
    if (!isSafePath(name, reason)) return "unsafe path (" + reason + ")";
    struct stat st;
    if (stat(name.c_str(), &st) != 0) return "file does not exist";
    if (!S_ISREG(st.st_mode)) return "not a regular file";
    if (mkdir(BACKUP_DIR.c_str(), 0755) != 0 && errno != EEXIST) return string("cannot create backup dir: ") + strerror(errno);
    string base = name.substr(name.find_last_of('/') + 1);
    string dst = BACKUP_DIR + "/" + base + "." + currentDateTime("%Y%m%d_%H%M%S") + ".bak";
    string err;
    if (!copyFileRaw(name, dst, err)) return "copy failed: " + err;
    ok = true;
    return dst + " (" + formatBytes(st.st_size) + ")";
}

static void automaticBackup() {
    printHeader("AUTOMATIC BACKUP");
    string line = promptLine("Enter file names to back up (separated by spaces): ");
    istringstream iss(line);
    string name;
    int okCount = 0, total = 0;
    cout << endl;
    while (iss >> name) {
        ++total;
        bool ok;
        string result = backupOneFile(name, ok);
        cout << (ok ? "  [OK]     " : "  [FAILED] ") << name << " -> " << result << endl;
        logOperation("Advanced: Backup '" + name + "' " + result, ok);
        if (ok) ++okCount;
    }
    cout << "\nBackup finished: " << okCount << " of " << total << " file(s) backed up into '"
         << BACKUP_DIR << "/'." << endl;
}

// FEATURE 3 - Process Status Search: PID and STATUS of matching processes.
static void processStatusSearch() {
    printHeader("PROCESS STATUS SEARCH");
    string name = promptLine("Enter process name: ");
    if (!isValidProcessName(name)) {
        cout << "Error: invalid process name." << endl;
        return;
    }
    string out = runCommand("pgrep -- '" + name + "'");
    if (trim(out).empty()) {
        cout << "\nProcess '" << name << "' not found!" << endl;
        logOperation("Advanced: Status search '" + name + "' - not found", false);
        return;
    }
    cout << "\nProcess Found!\n" << endl;
    cout << left << setw(8) << "PID" << setw(8) << "PPID" << setw(16) << "NAME"
         << setw(10) << "THREADS" << setw(12) << "MEMORY" << "STATUS" << endl;
    cout << string(80, '-') << endl;
    istringstream iss(out);
    pid_t pid;
    while (iss >> pid) {
        string state = procStatusField(pid, "State");
        if (state.empty()) continue;                // process ended meanwhile
        string rss = procStatusField(pid, "VmRSS");
        cout << setw(8) << pid << setw(8) << procStatusField(pid, "PPid")
             << setw(16) << procStatusField(pid, "Name") << setw(10) << procStatusField(pid, "Threads")
             << setw(12) << (rss.empty() ? "-" : rss) << state[0] << " = " << describeState(state[0]) << endl;
    }
    cout << right;
    logOperation("Advanced: Process status search '" + name + "'");
}

// FEATURE 4 - view the Execution Log.
static void viewExecutionLog() {
    printHeader("EXECUTION LOG (last 25 entries)");
    ifstream log(g_projectDir + "/" + LOG_FILE);
    if (!log) { cout << "The log file is empty or does not exist yet." << endl; return; }
    vector<string> lines;
    string line;
    while (getline(log, line)) lines.push_back(line);
    size_t start = lines.size() > 25 ? lines.size() - 25 : 0;
    for (size_t i = start; i < lines.size(); ++i) cout << lines[i] << endl;
    cout << "\nTotal operations logged: " << lines.size() << "  (file: " << LOG_FILE << ")" << endl;
}

// FEATURE 6 - Resource Warning when memory/disk usage crosses a threshold.
static void resourceWarning() {
    printHeader("RESOURCE WARNING");
    int threshold = promptInt("Enter warning threshold in percent (1-100, recommended 80): ", 1, 100);
    MemoryStats mem = getMemoryStats();
    DiskStats disk = getDiskStats("/");
    cout << "\nThreshold: " << threshold << "%\n" << endl;
    cout << "Memory usage : " << usageBar(mem.percent) << endl;
    cout << "Disk usage   : " << usageBar(disk.percent) << "\n" << endl;
    bool warned = false;
    if (mem.percent >= threshold) {
        cout << "*** WARNING: Memory usage (" << fixed << setprecision(1) << mem.percent
             << "%) has crossed the " << threshold << "% threshold! ***" << endl;
        warned = true;
    }
    if (disk.percent >= threshold) {
        cout << "*** WARNING: Disk usage (" << fixed << setprecision(1) << disk.percent
             << "%) has crossed the " << threshold << "% threshold! ***" << endl;
        warned = true;
    }
    if (!warned) cout << "OK: memory and disk usage are below the " << threshold << "% threshold." << endl;
    logOperation("Advanced: Resource check at " + to_string(threshold) + "% threshold" + (warned ? " - WARNING" : " - OK"));
}

// FEATURE 7 - Multiple Child Management: 4 children, different exit codes, waitpid().
static void multipleChildManagement() {
    printHeader("MULTIPLE CHILD MANAGEMENT");
    struct Job { const char* task; int exitCode; };
    const Job jobs[] = {
        {"validate input data   (success)", 0},
        {"open a missing config (error)  ", 1},
        {"parse a bad record    (error)  ", 2},
        {"network unreachable   (error)  ", 3},
    };
    const int N = 4;
    pid_t pids[N];
    cout << "Parent PID: " << getpid() << " creating " << N << " children...\n" << endl;
    for (int i = 0; i < N; ++i) {
        cout << flush;
        pids[i] = fork();
        if (pids[i] < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; pids[i] = -1; continue; }
        if (pids[i] == 0) {
            usleep(150000 * (i + 1));
            cout << "Child " << i + 1 << " (PID " << getpid() << "): task = " << jobs[i].task
                 << " -> exit(" << jobs[i].exitCode << ")" << endl;
            exit(jobs[i].exitCode);
        }
    }
    sleep(1);
    cout << "\nParent: collecting each child with waitpid(pid, &status, 0):\n" << endl;
    cout << "+-------+---------+-----------+------------------------------+" << endl;
    cout << "| Child | PID     | Exit code | Result                       |" << endl;
    cout << "+-------+---------+-----------+------------------------------+" << endl;
    for (int i = 0; i < N; ++i) {
        if (pids[i] < 0) continue;
        int status;
        waitpid(pids[i], &status, 0);
        int code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        cout << "| " << left << setw(6) << i + 1 << "| " << setw(8) << pids[i] << "| "
             << setw(10) << code << "| " << setw(29) << (code == 0 ? "SUCCESS" : "FAILED (error code)") << "|" << right << endl;
    }
    cout << "+-------+---------+-----------+------------------------------+" << endl;
    logOperation("Advanced: Multiple child management (4 children, codes 0-3)");
}

// ============================================================================
//  INTEGRATION CHALLENGE : STUDENT FILE PROCESSING SYSTEM
// ============================================================================
static void integrationChallenge() {
    printHeader("INTEGRATION CHALLENGE: STUDENT FILE PROCESSING SYSTEM");
    const string dir  = "StudentRecords";
    const string file = dir + "/student.txt";
    logOperation("Integration: started");

    // STEP 1 - create the directory
    cout << "[Step 1] Creating directory '" << dir << "'..." << endl;
    if (mkdir(dir.c_str(), 0755) == 0)       cout << "         Directory created successfully." << endl;
    else if (errno == EEXIST)                 cout << "         Directory already exists - reusing it." << endl;
    else { cout << "         Error: " << strerror(errno) << endl; logOperation("Integration: mkdir", false); return; }

    // STEP 2 - create student.txt inside it
    cout << "[Step 2] Creating file '" << file << "'..." << endl;
    {
        ofstream out(file, ios::trunc);
        if (!out) { cout << "         Error: cannot create file: " << strerror(errno) << endl; logOperation("Integration: create file", false); return; }
        out << "# Student Records - created by the Linux System Administration Toolkit\n"
            << "# Created on: " << currentDateTime() << "\n"
            << "RollNo,Name,Course,Marks\n"
            << "CS-001,Ahmed Raza,Operating Systems,86\n"
            << "CS-002,Fatima Noor,Operating Systems,91\n"
            << "CS-003,Bilal Hassan,Operating Systems,78\n"
            << "CS-004,Ayesha Tariq,Operating Systems,88\n";
    }
    cout << "         File created successfully." << endl;

    // STEP 3 - set permission 644
    cout << "[Step 3] Setting permissions of '" << file << "' to 644..." << endl;
    if (chmod(file.c_str(), 0644) != 0) {
        cout << "         Error: chmod failed: " << strerror(errno) << endl;
        logOperation("Integration: chmod 644", false);
        return;
    }
    struct stat st;
    stat(file.c_str(), &st);
    cout << "         Permissions are now " << octalString(st.st_mode) << " (" << permissionString(st.st_mode) << ")" << endl;

    // STEP 4 - fork()
    cout << "[Step 4] Creating a child process with fork()..." << endl;
    cout << flush;
    pid_t pid = fork();
    if (pid < 0) {
        cout << "         Error: fork() failed: " << strerror(errno) << endl;
        logOperation("Integration: fork", false);
        return;
    }
    if (pid == 0) {
        // STEP 5 - CHILD replaces itself with a separate program using exec()
        cout << "         Child (PID " << getpid() << ", parent " << getppid() << ") created." << endl;
        cout << "[Step 5] Child: executing separate program '" << HELPER_PROG << " " << file << "' with execl()...\n" << endl;
        execl(HELPER_PROG.c_str(), "helper", file.c_str(), (char*)NULL);
        // Reached only if ./helper is missing: fall back to the system program 'cat'.
        cout << "         execl(" << HELPER_PROG << ") failed: " << strerror(errno)
             << " - falling back to execlp(\"cat\")" << endl;
        execlp("cat", "cat", file.c_str(), (char*)NULL);
        cout << "         execlp(cat) failed: " << strerror(errno) << endl;
        exit(127);
    }

    // STEP 6 - PARENT waits (blocks) for the child to finish
    int status;
    if (waitpid(pid, &status, 0) == -1) {
        cout << "         Error: waitpid() failed: " << strerror(errno) << endl;
        return;
    }
    cout << "\n[Step 6] Parent (PID " << getpid() << "): waitpid() was blocking until child "
         << pid << " finished - child has now ended." << endl;

    // STEP 7 - final process status
    cout << "[Step 7] Final process status:" << endl;
    cout << "         ";
    printExitStatus("Child", pid, status);
    bool childOk = WIFEXITED(status) && WEXITSTATUS(status) == 0;
    cout << "         Result: " << (childOk ? "program executed SUCCESSFULLY" : "program FAILED") << endl;

    // STEP 8 - backup of the student file
    cout << "[Step 8] Creating a backup of '" << file << "'..." << endl;
    bool ok;
    string result = backupOneFile(file, ok);
    cout << "         " << (ok ? "Backup created: " : "Backup FAILED: ") << result << endl;

    cout << "\n================ INTEGRATION SUMMARY ================" << endl;
    cout << "  Directory   : " << dir << "/" << endl;
    cout << "  File        : " << file << " (" << octalString(st.st_mode) << ")" << endl;
    cout << "  Child PID   : " << pid << " -> " << (childOk ? "exit status 0" : "failed") << endl;
    cout << "  Backup      : " << (ok ? "created" : "failed") << endl;
    cout << "  Overall     : " << ((childOk && ok) ? "ALL 8 STEPS COMPLETED SUCCESSFULLY" : "COMPLETED WITH ERRORS") << endl;
    cout << "=====================================================" << endl;
    logOperation("Integration: completed (child status " + to_string(WIFEXITED(status) ? WEXITSTATUS(status) : -1) + ")", childOk && ok);
}

static void moduleAdvancedFeatures() {
    printHeader("ADVANCED FEATURES");
    cout << "1. System Health Report\n"
         << "2. Automatic Backup\n"
         << "3. Process Status Search\n"
         << "4. View Execution Log\n"
         << "5. Permission Analyzer\n"
         << "6. Resource Warning\n"
         << "7. Multiple Child Management\n"
         << "8. Integration Challenge (Student File Processing System)\n"
         << "9. Back to Main Menu\n" << endl;
    switch (promptInt("Enter choice: ", 1, 9)) {
        case 1: systemHealthReport();      break;
        case 2: automaticBackup();         break;
        case 3: processStatusSearch();     break;
        case 4: viewExecutionLog();        break;
        case 5: permissionAnalyzer();      break;
        case 6: resourceWarning();         break;
        case 7: multipleChildManagement(); break;
        case 8: integrationChallenge();    break;
        default: break;
    }
}

// ============================================================================
//  MAIN MENU
// ============================================================================
static void showMainMenu() {
    cout << "\n========================================\n"
         << " LINUX SYSTEM ADMINISTRATION TOOLKIT\n"
         << "========================================\n"
         << "1. System Information\n"
         << "2. Process Monitoring\n"
         << "3. File and Directory Management\n"
         << "4. Process Creation (fork)\n"
         << "5. Process Execution (exec)\n"
         << "6. Process Termination and Synchronization\n"
         << "7. File Permissions Management\n"
         << "8. Advanced Features\n"
         << "9. Exit\n" << endl;
}

int main() {
    // Remember the project directory: all file operations stay inside it.
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof cwd) == nullptr) {
        perror("getcwd");
        return 1;
    }
    g_projectDir = cwd;
    g_echoInput = !isatty(STDIN_FILENO);   // echo answers when input is redirected
    logOperation("Toolkit started (PID " + to_string(getpid()) + ")");

    while (true) {
        reapTestProcesses(false);          // collect finished test processes (no zombies)
        showMainMenu();
        string line;
        cout << "Enter your choice: " << flush;
        line = readInputLine();

        // Validate the main-menu choice (non-numeric and out-of-range input).
        char* end = nullptr;
        long choice = strtol(line.c_str(), &end, 10);
        if (line.empty() || *end != '\0') {
            cout << "\n[!] Invalid input '" << line << "'. Please enter a number from 1 to 9." << endl;
            logOperation("Main menu: invalid input '" + line + "'", false);
            continue;
        }
        if (choice < 1 || choice > 9) {
            cout << "\n[!] Invalid choice " << choice << ". Please select an option between 1 and 9." << endl;
            logOperation("Main menu: invalid choice " + to_string(choice), false);
            continue;
        }

        switch (choice) {
            case 1: moduleSystemInformation(); break;
            case 2: moduleProcessMonitoring(); break;
            case 3: moduleFileManagement();    break;
            case 4: moduleProcessCreation();   break;
            case 5: moduleProcessExecution();  break;
            case 6: moduleTerminationSync();   break;
            case 7: modulePermissions();       break;
            case 8: moduleAdvancedFeatures();  break;
            case 9:
                reapTestProcesses(true);
                logOperation("Toolkit exited normally");
                cout << "\nThank you for using the Linux System Administration Toolkit. Goodbye!" << endl;
                return 0;
        }
        pressEnterToContinue();            // return to the main menu after every operation
    }
}
