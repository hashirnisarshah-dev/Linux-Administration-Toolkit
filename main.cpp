#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <iomanip>
#include <climits>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <csignal>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace std;

const string LOG_FILE = "toolkit.log";
const string STUDENT_DIR = "StudentRecords";

string currentTimestamp() {
    time_t now = time(nullptr);
    char buffer[64];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buffer);
}

void logEvent(const string& message) {
    ofstream log(LOG_FILE, ios::app);
    if (log) {
        log << "[" << currentTimestamp() << "] " << message << "\n";
    }
}

string runCommand(const string& command) {
    string output;
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe == nullptr) {
        return "";
    }
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    pclose(pipe);
    return output;
}

string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) {
        return "";
    }
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

void printHeader(const string& title) {
    cout << "\n-------- " << title << " --------\n";
}

void waitForEnter() {
    cout << "\nPress Enter to continue...";
    string ignored;
    getline(cin, ignored);
}

string readLine(const string& prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) {
        cout << "\nInput closed. Exiting toolkit.\n";
        logEvent("Input closed unexpectedly. Toolkit exited.");
        exit(0);
    }
    return trim(line);
}

int readInt(const string& prompt, int minValue, int maxValue) {
    while (true) {
        string text = readLine(prompt);
        if (!text.empty()) {
            char* end = nullptr;
            errno = 0;
            long value = strtol(text.c_str(), &end, 10);
            if (errno == 0 && *end == '\0' && value >= minValue && value <= maxValue) {
                return static_cast<int>(value);
            }
        }
        cout << "Invalid input. Please enter a number from "
             << minValue << " to " << maxValue << ".\n";
    }
}

bool isSafeName(const string& name) {
    if (name.empty() || name.size() > 100 || name == "." || name == "..") {
        return false;
    }
    for (char c : name) {
        if (!(isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.')) {
            return false;
        }
    }
    return true;
}

string askSafeName(const string& prompt) {
    string name = readLine(prompt);
    if (!isSafeName(name)) {
        cout << "Invalid name. Use letters, numbers, '.', '_' or '-' only (no spaces or slashes).\n";
        return "";
    }
    return name;
}

bool fileExists(const string& path) {
    struct stat info;
    return stat(path.c_str(), &info) == 0;
}

string permissionString(mode_t mode) {
    string s;
    s += (mode & S_IRUSR) ? 'r' : '-';
    s += (mode & S_IWUSR) ? 'w' : '-';
    s += (mode & S_IXUSR) ? 'x' : '-';
    s += (mode & S_IRGRP) ? 'r' : '-';
    s += (mode & S_IWGRP) ? 'w' : '-';
    s += (mode & S_IXGRP) ? 'x' : '-';
    s += (mode & S_IROTH) ? 'r' : '-';
    s += (mode & S_IWOTH) ? 'w' : '-';
    s += (mode & S_IXOTH) ? 'x' : '-';
    return s;
}

string octalPermissions(mode_t mode) {
    char buffer[8];
    snprintf(buffer, sizeof(buffer), "%03o", static_cast<unsigned>(mode & 0777));
    return string(buffer);
}

string formatTime(time_t value) {
    char buffer[64];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localtime(&value));
    return string(buffer);
}

bool copyFileContents(const string& source, const string& destination) {
    int in = open(source.c_str(), O_RDONLY);
    if (in < 0) {
        return false;
    }
    int out = open(destination.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (out < 0) {
        int savedError = errno;
        close(in);
        errno = savedError;
        return false;
    }

    char buffer[4096];
    ssize_t count;
    bool ok = true;
    while ((count = read(in, buffer, sizeof(buffer))) > 0) {
        if (write(out, buffer, static_cast<size_t>(count)) != count) {
            ok = false;
            break;
        }
    }
    if (count < 0) {
        ok = false;
    }
    close(in);
    close(out);
    return ok;
}

string valueOrNotAvailable(const string& command) {
    string value = trim(runCommand(command));
    return value.empty() ? "Not available" : value;
}

void showSystemInfo() {
    printHeader("SYSTEM INFORMATION");

    const char* user = getenv("USER");
    cout << "Username:          " << (user ? user : "unknown") << "\n";
    cout << "Operating System:  " << valueOrNotAvailable("uname -sr") << "\n";
    cout << "Current Date/Time: " << currentTimestamp() << "\n";
    cout << "CPU Information:   "
         << valueOrNotAvailable("grep -m1 'model name' /proc/cpuinfo | cut -d: -f2") << "\n";
    cout << "Memory Usage:      "
         << valueOrNotAvailable(R"cmd(free -h | awk '/Mem:/ {print $3 " used of " $2}')cmd") << "\n";
    cout << "Disk Usage:        "
         << valueOrNotAvailable(R"cmd(df -h . | awk 'NR==2 {print $3 " used of " $2 " (" $5 ")"}')cmd") << "\n";
    cout << "System Uptime:     " << valueOrNotAvailable("uptime -p") << "\n";

    cout << "System information displayed successfully!\n";
    logEvent("Viewed system information");
}

void listProcesses() {
    printHeader("RUNNING PROCESSES (top 15 by memory)");
    cout << runCommand("ps -eo pid,stat,comm --sort=-%mem | head -n 16");
    logEvent("Listed running processes");
}

void searchProcess() {
    string name = askSafeName("Enter process name: ");
    if (name.empty()) {
        return;
    }

    string matches = trim(runCommand("pgrep -l " + name + " 2>/dev/null"));
    if (matches.empty()) {
        cout << "Process Not Found: no running process named '" << name << "'.\n";
    } else {
        cout << "Process Found!\n";
        cout << "PID    NAME\n" << matches << "\n";
    }
    logEvent("Searched for process '" + name + "'");
}

void terminateProcess() {
    int pid = readInt("Enter PID to terminate (0 to cancel): ", 0, INT_MAX);
    if (pid == 0) {
        cout << "Cancelled.\n";
        return;
    }
    if (pid == getpid()) {
        cout << "Refusing to terminate the toolkit itself.\n";
        return;
    }

    if (kill(pid, SIGTERM) == 0) {
        cout << "Process " << pid << " terminated (SIGTERM sent).\n";
        logEvent("Terminated process " + to_string(pid));
    } else if (errno == ESRCH) {
        cout << "Error: process " << pid << " does not exist.\n";
    } else {
        cout << "Error: could not terminate process " << pid << ": " << strerror(errno) << "\n";
    }
}

void processMonitoringMenu() {
    while (true) {
        printHeader("PROCESS MONITORING");
        cout << "1. Display Running Processes\n"
             << "2. Search for a Process\n"
             << "3. Terminate a Process\n"
             << "0. Back to Main Menu\n";

        int choice = readInt("Enter choice: ", 0, 3);
        if (choice == 0) {
            return;
        }
        if (choice == 1) listProcesses();
        else if (choice == 2) searchProcess();
        else terminateProcess();

        waitForEnter();
    }
}

void createFile() {
    string name = askSafeName("Enter file name: ");
    if (name.empty()) return;

    if (fileExists(name)) {
        cout << "Error: '" << name << "' already exists.\n";
        return;
    }
    int fd = open(name.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
    if (fd < 0) {
        cout << "Error: could not create file: " << strerror(errno) << "\n";
        return;
    }
    close(fd);
    cout << "File created successfully!\n";
    logEvent("Created file " + name);
}

void createDirectory() {
    string name = askSafeName("Enter directory name: ");
    if (name.empty()) return;

    if (mkdir(name.c_str(), 0755) == 0) {
        cout << "Directory created successfully!\n";
        logEvent("Created directory " + name);
    } else if (errno == EEXIST) {
        cout << "Error: '" << name << "' already exists.\n";
    } else {
        cout << "Error: could not create directory: " << strerror(errno) << "\n";
    }
}

void listFiles() {
    printHeader("FILES IN CURRENT DIRECTORY");
    DIR* dir = opendir(".");
    if (dir == nullptr) {
        cout << "Error: could not open the current directory: " << strerror(errno) << "\n";
        return;
    }

    cout << left << setw(30) << "Name" << setw(12) << "Type" << "Size (bytes)\n";
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string name = entry->d_name;
        if (name[0] == '.') continue;

        struct stat info;
        if (stat(name.c_str(), &info) != 0) continue;
        string type = S_ISDIR(info.st_mode) ? "Directory" : "File";
        cout << left << setw(30) << name << setw(12) << type << info.st_size << "\n";
    }
    closedir(dir);
    logEvent("Listed files in current directory");
}

void copyFile() {
    string source = askSafeName("Enter source file name: ");
    if (source.empty()) return;
    string destination = askSafeName("Enter destination file name: ");
    if (destination.empty()) return;

    struct stat info;
    if (stat(source.c_str(), &info) != 0) {
        cout << "Error: source file '" << source << "' does not exist.\n";
        return;
    }
    if (!S_ISREG(info.st_mode)) {
        cout << "Error: '" << source << "' is not a regular file.\n";
        return;
    }
    if (fileExists(destination)) {
        cout << "Error: '" << destination << "' already exists (duplicate name).\n";
        return;
    }
    if (copyFileContents(source, destination)) {
        cout << "File copied successfully!\n";
        logEvent("Copied " + source + " to " + destination);
    } else {
        cout << "Error: copy failed: " << strerror(errno) << "\n";
    }
}

void renameFile() {
    string oldName = askSafeName("Enter current file name: ");
    if (oldName.empty()) return;
    string newName = askSafeName("Enter new file name: ");
    if (newName.empty()) return;

    if (!fileExists(oldName)) {
        cout << "Error: '" << oldName << "' does not exist.\n";
        return;
    }
    if (fileExists(newName)) {
        cout << "Error: '" << newName << "' already exists (duplicate name).\n";
        return;
    }
    if (rename(oldName.c_str(), newName.c_str()) == 0) {
        cout << "File renamed successfully!\n";
        logEvent("Renamed " + oldName + " to " + newName);
    } else {
        cout << "Error: rename failed: " << strerror(errno) << "\n";
    }
}

void deleteFile() {
    string name = askSafeName("Enter file name to delete: ");
    if (name.empty()) return;

    if (!fileExists(name)) {
        cout << "Error: '" << name << "' does not exist.\n";
        return;
    }
    string answer = readLine("Are you sure you want to delete '" + name + "'? (y/n): ");
    if (answer != "y" && answer != "Y") {
        cout << "Deletion cancelled.\n";
        return;
    }
    if (unlink(name.c_str()) == 0) {
        cout << "File deleted successfully!\n";
        logEvent("Deleted file " + name);
    } else {
        cout << "Error: could not delete file: " << strerror(errno) << "\n";
    }
}

void showFileInfo() {
    string name = askSafeName("Enter file name: ");
    if (name.empty()) return;

    struct stat info;
    if (stat(name.c_str(), &info) != 0) {
        cout << "Error: '" << name << "' does not exist.\n";
        return;
    }
    cout << "Name:          " << name << "\n";
    cout << "Type:          " << (S_ISDIR(info.st_mode) ? "Directory" : "File") << "\n";
    cout << "Size:          " << info.st_size << " bytes\n";
    cout << "Permissions:   " << permissionString(info.st_mode)
         << " (" << octalPermissions(info.st_mode) << ")\n";
    cout << "Owner UID:     " << info.st_uid << "\n";
    cout << "Last modified: " << formatTime(info.st_mtime) << "\n";
    logEvent("Viewed file information for " + name);
}

void fileManagementMenu() {
    while (true) {
        printHeader("FILE AND DIRECTORY MANAGEMENT");
        cout << "1. Create File\n"
             << "2. Create Directory\n"
             << "3. Copy File\n"
             << "4. Rename / Move File\n"
             << "5. Delete File\n"
             << "6. List Files\n"
             << "7. Display File Information\n"
             << "0. Back to Main Menu\n";

        int choice = readInt("Enter choice: ", 0, 7);
        if (choice == 0) return;

        switch (choice) {
            case 1: createFile();      break;
            case 2: createDirectory(); break;
            case 3: copyFile();        break;
            case 4: renameFile();      break;
            case 5: deleteFile();      break;
            case 6: listFiles();       break;
            case 7: showFileInfo();    break;
        }
        waitForEnter();
    }
}

void demoForkChildren() {
    printHeader("PROCESS CREATION (fork)");
    cout << "Creating child processes...\n";
    cout << "Parent PID: " << getpid() << "\n";
    cout << flush;

    const int CHILD_COUNT = 2;
    for (int i = 1; i <= CHILD_COUNT; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            cout << "Error: fork() failed: " << strerror(errno) << "\n";
            break;
        }
        if (pid == 0) {
            cout << "Child " << i << " PID: " << getpid()
                 << " (parent PID: " << getppid() << ")\n" << flush;
            sleep(1);
            cout << "Child " << i << ": Task completed.\n" << flush;
            _exit(0);
        }
    }

    cout << "Parent: Doing my own work while the children run...\n" << flush;

    for (int i = 0; i < CHILD_COUNT; i++) {
        int status = 0;
        if (wait(&status) == -1) {
            cout << "Error: wait() failed: " << strerror(errno) << "\n";
            break;
        }
    }
    cout << "Parent: Both child processes completed.\n";
    logEvent("Created and waited for " + to_string(CHILD_COUNT) + " child processes with fork()");
}

void explainExec() {
    cout << "\nWhy do statements after a successful exec() never run?\n"
         << "exec() replaces the calling process's program with a new one. The old code,\n"
         << "data, and stack are discarded, so the lines after exec() are not part of the\n"
         << "new program. Those lines run only if exec() fails and returns -1.\n";
}

void demoExec() {
    printHeader("PROCESS EXECUTION (exec)");
    cout << "Before exec() call\n";
    cout << "Executing another program...\n" << flush;

    pid_t pid = fork();
    if (pid < 0) {
        cout << "Error: fork() failed: " << strerror(errno) << "\n";
        return;
    }

    if (pid == 0) {
        execlp("echo", "echo", "Hello from the executed program!", (char*)nullptr);
        perror("Execution failed");
        _exit(1);
    }

    int status = 0;
    waitpid(pid, &status, 0);

    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        cout << "Execution completed.\n";
        logEvent("Executed 'echo' with execlp() successfully");
    } else {
        cout << "Execution failed: the program could not be started.\n";
        logEvent("execlp() of 'echo' failed");
    }
    explainExec();
}

void explainTerminationTypes() {
    cout << "\n-------- NORMAL, ORPHAN, AND ZOMBIE PROCESSES --------\n";
    cout << "Normal termination: a child calls exit() and its parent collects the exit\n"
         << "  status with wait() or waitpid().\n\n";
    cout << "Orphan process: the parent ends before the child. The child is 'adopted' by\n"
         << "  a system process (usually PID 1 or a subreaper), which collects its status.\n\n";
    cout << "Zombie process: the child ends but the parent has not yet called wait().\n"
         << "  The child's entry stays in the process table (state 'Z' in ps) until the\n"
         << "  parent reaps it. A zombie uses no CPU or memory, but its PID remains taken.\n";
}

void demoExitAndWait() {
    printHeader("PROCESS TERMINATION AND SYNCHRONIZATION");
    int code = readInt("Enter the exit code the child should use (0 or 1): ", 0, 1);

    cout << "Parent: Waiting for child...\n" << flush;

    pid_t pid = fork();
    if (pid < 0) {
        cout << "Error: fork() failed: " << strerror(errno) << "\n";
        return;
    }
    if (pid == 0) {
        cout << "Child: Performing task...\n" << flush;
        sleep(1);
        cout << "Child: Task completed.\n";
        cout << "Child: Terminating with exit(" << code << ").\n" << flush;
        exit(code);
    }

    int status = 0;
    pid_t finished = waitpid(pid, &status, 0);
    if (finished == -1) {
        cout << "Error: waitpid() failed: " << strerror(errno) << "\n";
        return;
    }

    cout << "Parent: Child process finished.\n";
    if (WIFEXITED(status)) {
        cout << "Child Exit Status: " << WEXITSTATUS(status) << "\n";
    } else if (WIFSIGNALED(status)) {
        cout << "Child was terminated by signal " << WTERMSIG(status) << ".\n";
    }
    logEvent("Child " + to_string(pid) + " exited with status " + to_string(WEXITSTATUS(status)));
}

void demoOrphan() {
    printHeader("ORPHAN PROCESS DEMO");
    cout << "Parent PID: " << getpid() << "\n" << flush;

    pid_t middle = fork();
    if (middle == 0) {
        pid_t grandchild = fork();
        if (grandchild == 0) {
            cout << "Grandchild PID " << getpid() << ": my parent PID is " << getppid()
                 << " (the middle process).\n" << flush;
            sleep(2);
            cout << "Grandchild PID " << getpid() << ": my parent PID is now " << getppid()
                 << " (adopted by a system process).\n" << flush;
            _exit(0);
        }
        sleep(1);
        _exit(0);
    }

    int status = 0;
    waitpid(middle, &status, 0);
    cout << "Parent: Middle process has ended. Waiting for the orphan to finish...\n" << flush;
    sleep(3);
    cout << "Parent: Orphan demo finished.\n";
    logEvent("Ran orphan process demo");
}

void demoZombie() {
    printHeader("ZOMBIE PROCESS DEMO");
    cout << flush;

    pid_t pid = fork();
    if (pid == 0) {
        cout << "Child PID " << getpid() << ": exiting now.\n" << flush;
        _exit(0);
    }

    sleep(1);
    cout << "Process table entry for child " << pid << " (STAT 'Z' means zombie):\n";
    cout << runCommand("ps -o pid,stat,comm -p " + to_string(pid));

    int status = 0;
    waitpid(pid, &status, 0);
    cout << "Parent: Zombie reaped. Exit status: " << WEXITSTATUS(status) << "\n";
    logEvent("Ran zombie process demo");
}

void terminationMenu() {
    while (true) {
        printHeader("PROCESS TERMINATION AND SYNCHRONIZATION");
        cout << "1. exit() and wait()/waitpid() demo\n"
             << "2. Orphan process demo\n"
             << "3. Zombie process demo\n"
             << "4. Explain normal, orphan, and zombie processes\n"
             << "0. Back to Main Menu\n";

        int choice = readInt("Enter choice: ", 0, 4);
        if (choice == 0) return;

        if (choice == 1)      demoExitAndWait();
        else if (choice == 2) demoOrphan();
        else if (choice == 3) demoZombie();
        else                  explainTerminationTypes();

        waitForEnter();
    }
}

void explainPermissions() {
    cout << "\nWhat the permission bits mean:\n";
    cout << "  r (read)    = 4  : view the file's contents, or list a directory\n";
    cout << "  w (write)   = 2  : change the file's contents, or add/remove entries in a directory\n";
    cout << "  x (execute) = 1  : run the file as a program, or enter a directory\n\n";
    cout << "Common values:\n";
    cout << "  755 = rwxr-xr-x : owner full access, everyone else can read and run\n";
    cout << "  644 = rw-r--r-- : owner can read and write, everyone else can read\n";
    cout << "  700 = rwx------ : only the owner has any access\n";
}

void viewPermissions() {
    string name = askSafeName("Enter file name: ");
    if (name.empty()) return;

    struct stat info;
    if (stat(name.c_str(), &info) != 0) {
        cout << "Error: '" << name << "' does not exist.\n";
        return;
    }
    cout << "Current Permissions: " << octalPermissions(info.st_mode)
         << " (" << permissionString(info.st_mode) << ")\n";
    logEvent("Viewed permissions of " + name);
}

void changePermissions() {
    string name = askSafeName("Enter file name: ");
    if (name.empty()) return;

    if (!fileExists(name)) {
        cout << "Error: '" << name << "' does not exist.\n";
        return;
    }

    string text = readLine("Enter new permissions in octal (for example 755, 644, 700): ");
    bool valid = text.size() == 3;
    for (char c : text) {
        if (c < '0' || c > '7') valid = false;
    }
    if (!valid) {
        cout << "Invalid permissions. Enter exactly three digits from 0 to 7.\n";
        return;
    }

    mode_t mode = static_cast<mode_t>(strtol(text.c_str(), nullptr, 8));
    if (chmod(name.c_str(), mode) != 0) {
        cout << "Error: permission change failed: " << strerror(errno) << "\n";
        return;
    }

    struct stat info;
    stat(name.c_str(), &info);
    cout << "Permissions updated successfully!\n";
    cout << "New Permissions: " << octalPermissions(info.st_mode)
         << " (" << permissionString(info.st_mode) << ")\n";
    logEvent("Changed permissions of " + name + " to " + text);
}

void permissionsMenu() {
    while (true) {
        printHeader("FILE PERMISSIONS MANAGEMENT");
        cout << "1. View file permissions\n"
             << "2. Change file permissions\n"
             << "3. Explain read, write, and execute\n"
             << "0. Back to Main Menu\n";

        int choice = readInt("Enter choice: ", 0, 3);
        if (choice == 0) return;

        if (choice == 1)      viewPermissions();
        else if (choice == 2) changePermissions();
        else                  explainPermissions();

        waitForEnter();
    }
}

string yesNo(bool value) {
    return value ? "Yes" : "No";
}

void permissionAnalyzer() {
    string name = askSafeName("Enter file name: ");
    if (name.empty()) return;

    struct stat info;
    if (stat(name.c_str(), &info) != 0) {
        cout << "Error: '" << name << "' does not exist.\n";
        return;
    }

    mode_t m = info.st_mode;
    cout << "Permissions for " << name << ": " << permissionString(m)
         << " (" << octalPermissions(m) << ")\n\n";

    cout << left << setw(10) << "Role" << setw(8) << "Read" << setw(8) << "Write" << "Execute\n";
    cout << left << setw(10) << "Owner"
         << setw(8) << yesNo(m & S_IRUSR) << setw(8) << yesNo(m & S_IWUSR) << yesNo(m & S_IXUSR) << "\n";
    cout << left << setw(10) << "Group"
         << setw(8) << yesNo(m & S_IRGRP) << setw(8) << yesNo(m & S_IWGRP) << yesNo(m & S_IXGRP) << "\n";
    cout << left << setw(10) << "Others"
         << setw(8) << yesNo(m & S_IROTH) << setw(8) << yesNo(m & S_IWOTH) << yesNo(m & S_IXOTH) << "\n";
    logEvent("Ran permission analyzer on " + name);
}

void viewExecutionLog() {
    printHeader("EXECUTION LOG (last 20 entries)");
    ifstream log(LOG_FILE);
    if (!log) {
        cout << "No log file yet. Perform some operations first.\n";
        return;
    }
    vector<string> lines;
    string line;
    while (getline(log, line)) {
        lines.push_back(line);
    }
    size_t start = lines.size() > 20 ? lines.size() - 20 : 0;
    for (size_t i = start; i < lines.size(); i++) {
        cout << lines[i] << "\n";
    }
}

void multipleChildManagement() {
    printHeader("MULTIPLE CHILD MANAGEMENT");
    const int CHILD_COUNT = 3;
    const int exitCodes[CHILD_COUNT] = {0, 1, 2};
    pid_t pids[CHILD_COUNT];

    cout << flush;
    for (int i = 0; i < CHILD_COUNT; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            cout << "Error: fork() failed: " << strerror(errno) << "\n";
            return;
        }
        if (pids[i] == 0) {
            cout << "Child " << (i + 1) << " PID " << getpid()
                 << " exiting with code " << exitCodes[i] << "\n" << flush;
            _exit(exitCodes[i]);
        }
    }

    for (int i = 0; i < CHILD_COUNT; i++) {
        int status = 0;
        if (waitpid(pids[i], &status, 0) == -1) {
            cout << "Error: waitpid() failed for child " << (i + 1) << "\n";
            continue;
        }
        if (WIFEXITED(status)) {
            cout << "Child " << (i + 1) << " (PID " << pids[i] << ") reported exit code "
                 << WEXITSTATUS(status) << "\n";
        }
    }
    cout << "Parent: All three children have been collected.\n";
    logEvent("Ran multiple child management demo");
}

void integrationChallenge() {
    printHeader("INTEGRATION CHALLENGE: Student File Processing");
    string studentFile = STUDENT_DIR + "/student.txt";
    string backupDir = STUDENT_DIR + "/backup";
    string backupFile = backupDir + "/student_backup.txt";

    if (mkdir(STUDENT_DIR.c_str(), 0755) == 0) {
        cout << "Step 1: Directory '" << STUDENT_DIR << "' created.\n";
    } else if (errno == EEXIST) {
        cout << "Step 1: Directory '" << STUDENT_DIR << "' already exists.\n";
    } else {
        cout << "Step 1 failed: " << strerror(errno) << "\n";
        return;
    }

    int fd = open(studentFile.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (fd < 0) {
        cout << "Step 2 failed: " << strerror(errno) << "\n";
        return;
    }
    const string content = "Student record file created by the Linux toolkit.\n";
    write(fd, content.c_str(), content.size());
    close(fd);
    cout << "Step 2: File '" << studentFile << "' created.\n";

    if (chmod(studentFile.c_str(), 0644) != 0) {
        cout << "Step 3 failed: " << strerror(errno) << "\n";
        return;
    }
    cout << "Step 3: Permissions set to 644 (rw-r--r--).\n";

    cout << flush;
    pid_t pid = fork();
    if (pid < 0) {
        cout << "Step 4 failed: " << strerror(errno) << "\n";
        return;
    }
    if (pid == 0) {
        cout << "Step 4: Child PID " << getpid() << " created. Step 5: running 'ls -l' with exec().\n" << flush;
        execlp("ls", "ls", "-l", studentFile.c_str(), (char*)nullptr);
        perror("Step 5 failed: exec");
        _exit(1);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    cout << "Step 6: Parent waited for child " << pid << ".\n";

    if (WIFEXITED(status)) {
        cout << "Step 7: Child finished with exit status " << WEXITSTATUS(status) << ".\n";
    } else {
        cout << "Step 7: Child did not exit normally.\n";
    }

    if (mkdir(backupDir.c_str(), 0755) != 0 && errno != EEXIST) {
        cout << "Step 8 failed: could not create backup folder: " << strerror(errno) << "\n";
        return;
    }
    unlink(backupFile.c_str());
    if (copyFileContents(studentFile, backupFile)) {
        cout << "Step 8: Backup created at '" << backupFile << "'.\n";
        cout << "Integration Challenge completed successfully!\n";
        logEvent("Completed integration challenge (student file processing)");
    } else {
        cout << "Step 8 failed: backup error: " << strerror(errno) << "\n";
    }
}

void advancedMenu() {
    while (true) {
        printHeader("ADVANCED FEATURES");
        cout << "1. Permission Analyzer\n"
             << "2. View Execution Log\n"
             << "3. Multiple Child Management\n"
             << "4. Integration Challenge (Student File Processing)\n"
             << "0. Back to Main Menu\n";

        int choice = readInt("Enter choice: ", 0, 4);
        if (choice == 0) return;

        if (choice == 1)      permissionAnalyzer();
        else if (choice == 2) viewExecutionLog();
        else if (choice == 3) multipleChildManagement();
        else                  integrationChallenge();

        waitForEnter();
    }
}

void printMainMenu() {
    cout << "\n========================================\n";
    cout << " LINUX SYSTEM ADMINISTRATION TOOLKIT\n";
    cout << "========================================\n";
    cout << "1. System Information\n"
         << "2. Process Monitoring\n"
         << "3. File and Directory Management\n"
         << "4. Process Creation (fork)\n"
         << "5. Process Execution (exec)\n"
         << "6. Process Termination and Synchronization\n"
         << "7. File Permissions Management\n"
         << "8. Advanced Features\n"
         << "9. Exit\n";
}

int main() {
    logEvent("Toolkit started");

    while (true) {
        printMainMenu();
        int choice = readInt("Enter your choice: ", 1, 9);

        switch (choice) {
            case 1: showSystemInfo(); waitForEnter();   break;
            case 2: processMonitoringMenu();            break;
            case 3: fileManagementMenu();               break;
            case 4: demoForkChildren(); waitForEnter(); break;
            case 5: demoExec();         waitForEnter(); break;
            case 6: terminationMenu();                  break;
            case 7: permissionsMenu();                  break;
            case 8: advancedMenu();                     break;
            case 9:
                cout << "Goodbye!\n";
                logEvent("Toolkit closed");
                return 0;
        }
    }
}
