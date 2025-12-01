# Smash – Mini Shell in C++

A small Unix-like shell implemented in C++.  
Supports built-in commands, external commands, pipes, redirection, and basic job control.

## Features
- Built-in commands: cd, pwd, chprompt, showpid, jobs, fg, kill, quit
- Run external programs using fork + exec
- Pipes (`|`, `|&`)
- Output redirection (`>`, `>>`)
- Background & foreground jobs
- Basic signal handling (Ctrl-C)

## Build
```bash
g++ -std=c++17 smash.cpp Commands.cpp signals.cpp -o smash
