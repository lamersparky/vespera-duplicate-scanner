#include "terminal.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <csignal>
#include <sys/wait.h>
#include <unistd.h>

bool ask_save_report() {
    if (!::isatty(STDIN_FILENO)) return false;
    std::string answer;
    for (;;) {
        std::cout << "Do you want to save the results to a file? [Y/n] " << std::flush;
        if (!std::getline(std::cin, answer)) return false;
        if (answer.empty() || answer == "y" || answer == "Y" ||
            answer == "yes" || answer == "YES") return true;
        if (answer == "n" || answer == "N" || answer == "no" || answer == "NO") return false;
        std::cout << "Please answer Y or n.\n";
    }
}

bool display_with_less(const std::string& text) {
    // A pager can exit early (for example, when less is unavailable or the user quits).
    // Ignore SIGPIPE here so a large report cannot terminate the scanner while writing.
    const auto old_sigpipe = std::signal(SIGPIPE, SIG_IGN);
    int pipefd[2];
    if (::pipe(pipefd) != 0) {
        std::cerr << "Warning: unable to create pager pipe; printing results directly.\n";
        std::cout << text;
        return false;
    }
    const pid_t pid = ::fork();
    if (pid < 0) {
        ::close(pipefd[0]); ::close(pipefd[1]);
        std::cerr << "Warning: unable to start less; printing results directly.\n";
        std::cout << text;
        return false;
    }
    if (pid == 0) {
        ::dup2(pipefd[0], STDIN_FILENO);
        ::close(pipefd[0]); ::close(pipefd[1]);
        const char* pager = std::getenv("PAGER");
        if (pager && std::string(pager) == "less") ::execlp("less", "less", "-R", "-F", "-X", static_cast<char*>(nullptr));
        else ::execlp("less", "less", "-R", "-F", "-X", static_cast<char*>(nullptr));
        _exit(127);
    }
    ::close(pipefd[0]);
    std::size_t offset = 0;
    while (offset < text.size()) {
        const ssize_t n = ::write(pipefd[1], text.data() + offset, text.size() - offset);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        offset += static_cast<std::size_t>(n);
    }
    ::close(pipefd[1]);
    int status = 0;
    while (::waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    std::signal(SIGPIPE, old_sigpipe);
    if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
        std::cerr << "Warning: less is unavailable; results were not paged.\n";
        return false;
    }
    return true;
}
