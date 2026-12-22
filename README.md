# Linux System Administration and Process Management Toolkit

A menu-driven Linux administration application developed in C++ as an Operating Systems Major Group Project at City University of Science and Information Technology (CUSIT), Peshawar.

## Project Overview

The Linux System Administration and Process Management Toolkit combines essential Linux system administration operations into one command-line application.

It demonstrates Linux commands, process management, file and directory operations, process synchronization, system calls, and file permission management through a user-friendly menu-driven interface.

## Project Objectives

- Understand basic Linux system administration.
- Implement Linux system calls using C++.
- Demonstrate process creation and execution.
- Manage files, directories, and permissions.
- Understand process synchronization and termination.
- Apply input validation and error handling.

## Features

### 1. System Information and Monitoring
- Display username and operating system information.
- Monitor CPU and memory usage.
- Display disk usage and system uptime.
- Show current date and time.

### 2. Process Monitoring and Management
- List running processes.
- Search processes by name.
- Terminate processes using their Process ID (PID).

### 3. File and Directory Management
- Create files and directories.
- Copy and rename files.
- Delete files with confirmation.
- List directory contents.
- Display file information.

### 4. Process Creation Using `fork()`
- Create child processes.
- Display parent and child process IDs.
- Demonstrate parent-child relationships.
- Synchronize processes using `wait()`.

### 5. Process Execution Using `exec()`
- Execute external Linux programs.
- Demonstrate `execlp()`.
- Understand how `exec()` replaces the current process image.

### 6. Process Termination and Synchronization
- Demonstrate `exit()` and `waitpid()`.
- Understand normal process termination.
- Demonstrate orphan processes.
- Demonstrate zombie processes.

### 7. File Permissions Management
- View file permissions in symbolic and octal formats.
- Change permissions using `chmod()`.
- Understand read, write, and execute permissions.

### 8. Advanced Features
- Permission Analyzer.
- Execution Log with timestamps.
- Multiple Child Process Management.
- Student File Processing Integration Challenge.

## Technologies Used

- **Programming Language:** C++
- **Operating System:** Ubuntu Linux
- **Virtualization:** Oracle VirtualBox
- **Compiler:** G++ (GNU Compiler Collection)
- **System Calls:** fork(), exec(), wait(), waitpid(), chmod(), stat(), open(), read(), write(), and others.

## Project Structure

```text
Linux-Administration-Toolkit/
│
├── main.cpp
├── toolkit
├── README.md
│
└── StudentRecords/
    ├── student.txt
    │
    └── backup/
        └── student_backup.txt
```

The project report (`OS_Project_Report.docx`) is also included in the repository.

## Installation and Execution

### Prerequisites

- Ubuntu Linux
- G++ compiler
- Terminal access

### Step 1: Install G++

```bash
sudo apt update
sudo apt install g++ build-essential
```

### Step 2: Clone the Repository

```bash
git clone https://github.com/YOUR-USERNAME/Linux-Administration-Toolkit.git
```

### Step 3: Navigate to the Project Directory

```bash
cd Linux-Administration-Toolkit
```

### Step 4: Compile the Source Code

```bash
g++ main.cpp -o toolkit
```

### Step 5: Run the Application

```bash
./toolkit
```

## Important System Calls

| System Call | Purpose |
|---|---|
| fork() | Creates a child process |
| execlp() | Executes another program |
| wait() | Waits for a child process |
| waitpid() | Waits for a specific child |
| exit() | Terminates a process |
| getpid() | Returns the current process ID |
| getppid() | Returns the parent process ID |
| kill() | Sends a signal to a process |
| open() | Opens or creates a file |
| read() | Reads file contents |
| write() | Writes file contents |
| mkdir() | Creates a directory |
| chmod() | Changes file permissions |
| stat() | Retrieves file information |

## Testing

The application was tested with valid and invalid inputs, including:

- Process searching and termination.
- File creation, copying, renaming, and deletion.
- Parent-child process creation.
- Process execution and synchronization.
- Orphan and zombie process demonstrations.
- File permission modification.
- Permission analysis.
- Multiple child process management.
- Integration Challenge.

## Project 

**Department:** Data Science  
**University:** City University of Science and Information Technology (CUSIT), Peshawar  
**Semester:** 5th Semester  
**Section:** L  



**Submitted To:** Ma'am Laiba Shahi

## Conclusion

This project demonstrates practical applications of Linux system administration and Operating Systems concepts using C++.

It provides hands-on experience with process creation, execution, synchronization, file management, system calls, and permission handling in a Linux environment.

---

**Operating Systems Major Project | CUSIT Peshawar**
