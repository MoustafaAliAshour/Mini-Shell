
/*
 * 
 *
 * Template file.
 * You will need to add more code here to execute the command table.
 *
 * NOTE: You are responsible for fixing any bugs this code may have!
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <glob.h>
#include <wordexp.h>
#include <vector>
#include <string>
#include <cctype>
#include <iostream>
#include <sstream>
#include "command.h"
#include "tokenizer.h"
#include "algorithm"
FILE* logFile = nullptr;

void sigchld_handler(int sig) {
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        if (logFile) {
            time_t now = time(NULL);
            fprintf(logFile, "Child process %d terminated at %s", pid, ctime(&now));
            fflush(logFile);
        }
    }
}

void sigint_handler(int sig) {
    printf("\n");
    Command::_currentCommand.prompt();
}

bool hasWildcard(const std::string& str) {
    return str.find('*') != std::string::npos || str.find('?') != std::string::npos;
}

std::vector<std::string> expandWildcard(const std::string& pattern) {
    std::vector<std::string> results;
    glob_t globbuf;

    int flags = GLOB_TILDE;
    int ret = glob(pattern.c_str(), flags, NULL, &globbuf);

    if (ret == 0 && globbuf.gl_pathc > 0) {
        for (size_t i = 0; i < globbuf.gl_pathc; i++) {
            results.push_back(globbuf.gl_pathv[i]);
        }
        std::sort(results.begin(), results.end());
        globfree(&globbuf);
    } else {
        results.push_back(pattern);
    }

    return results;
}

void parse(std::vector<Token> &tokens)
{
    Command::_currentCommand.clear();
    SimpleCommand *currentSimpleCommand = new SimpleCommand();

    for (size_t i = 0; i < tokens.size(); i++) {
        Token &token = tokens[i];

        if (token.type == TOKEN_EOF) {
            break;
        }
        else if (token.type == TOKEN_COMMAND || token.type == TOKEN_ARGUMENT) {
            if (hasWildcard(token.value)) {
                std::vector<std::string> expanded = expandWildcard(token.value);
                for (const std::string& file : expanded) {
                    currentSimpleCommand->insertArgument(strdup(file.c_str()));
                }
            } else {
                currentSimpleCommand->insertArgument(strdup(token.value.c_str()));
            }
        }
        else if (token.type == TOKEN_PIPE) {
            Command::_currentCommand.insertSimpleCommand(currentSimpleCommand);
            currentSimpleCommand = new SimpleCommand();
        }
        else if (token.type == TOKEN_REDIRECT) {
            if (i + 1 < tokens.size() &&
                (tokens[i+1].type == TOKEN_ARGUMENT || tokens[i+1].type == TOKEN_COMMAND)) {
                Command::_currentCommand._outFile = strdup(tokens[i+1].value.c_str());
            Command::_currentCommand._append = 0;
            i++;
                }
        }
        else if (token.type == TOKEN_APPEND) {
            if (i + 1 < tokens.size() &&
                (tokens[i+1].type == TOKEN_ARGUMENT || tokens[i+1].type == TOKEN_COMMAND)) {
                Command::_currentCommand._outFile = strdup(tokens[i+1].value.c_str());
            Command::_currentCommand._append = 1;
            i++;
                }
        }
        else if (token.type == TOKEN_INPUT) {
            if (i + 1 < tokens.size() &&
                (tokens[i+1].type == TOKEN_ARGUMENT || tokens[i+1].type == TOKEN_COMMAND)) {
                Command::_currentCommand._inputFile = strdup(tokens[i+1].value.c_str());
            i++;
                }
        }
        else if (token.type == TOKEN_ERROR) {
            if (i + 1 < tokens.size() &&
                (tokens[i+1].type == TOKEN_ARGUMENT || tokens[i+1].type == TOKEN_COMMAND)) {
                Command::_currentCommand._errFile = strdup(tokens[i+1].value.c_str());
            i++;
                }
        }
        else if (token.type == TOKEN_REDIRECT_AND_ERROR) {
            if (i + 1 < tokens.size() &&
                (tokens[i+1].type == TOKEN_ARGUMENT || tokens[i+1].type == TOKEN_COMMAND)) {
                Command::_currentCommand._outFile = strdup(tokens[i+1].value.c_str());
            Command::_currentCommand._errFile = strdup(tokens[i+1].value.c_str());
            Command::_currentCommand._out_error = 1;
            i++;
                }
        }
        else if (token.type == TOKEN_BACKGROUND) {
            Command::_currentCommand._background = 1;
        }
    }

    if (currentSimpleCommand->_numberOfArguments > 0) {
        Command::_currentCommand.insertSimpleCommand(currentSimpleCommand);
    } else {
        delete currentSimpleCommand;
    }

    Command::_currentCommand.execute();
}

SimpleCommand::SimpleCommand()
{
    _numberOfAvailableArguments = 5;
    _numberOfArguments = 0;
    _arguments = (char **)malloc(_numberOfAvailableArguments * sizeof(char *));
}

void SimpleCommand::insertArgument(char *argument)
{
    if (_numberOfAvailableArguments == _numberOfArguments + 1)
    {
        _numberOfAvailableArguments *= 2;
        _arguments = (char **)realloc(_arguments,
                                      _numberOfAvailableArguments * sizeof(char *));
    }

    _arguments[_numberOfArguments] = argument;
    _arguments[_numberOfArguments + 1] = NULL;

    _numberOfArguments++;
}

Command::Command()
{
    _numberOfAvailableSimpleCommands = 1;
    _simpleCommands = (SimpleCommand **)
    malloc(_numberOfSimpleCommands * sizeof(SimpleCommand *));

    _numberOfSimpleCommands = 0;
    _outFile = 0;
    _inputFile = 0;
    _errFile = 0;
    _background = 0;
    _append = 0;
    _out_error = 0;
}

void Command::insertSimpleCommand(SimpleCommand *simpleCommand)
{
    if (_numberOfAvailableSimpleCommands == _numberOfSimpleCommands)
    {
        _numberOfAvailableSimpleCommands *= 2;
        _simpleCommands = (SimpleCommand **)realloc(_simpleCommands,
                                                    _numberOfAvailableSimpleCommands * sizeof(SimpleCommand *));
    }

    _simpleCommands[_numberOfSimpleCommands] = simpleCommand;
    _numberOfSimpleCommands++;
}

void Command::clear()
{
    for (int i = 0; i < _numberOfSimpleCommands; i++)
    {
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++)
        {
            free(_simpleCommands[i]->_arguments[j]);
        }

        free(_simpleCommands[i]->_arguments);
        free(_simpleCommands[i]);
    }

    if (_outFile)
    {
        free(_outFile);
    }

    if (_inputFile)
    {
        free(_inputFile);
    }

    if (_errFile)
    {
        free(_errFile);
    }

    _numberOfSimpleCommands = 0;
    _outFile = 0;
    _inputFile = 0;
    _errFile = 0;
    _background = 0;
    _append = 0;
    _out_error = 0;
}

void Command::print()
{
    printf("\n\n");
    printf("COMMAND TABLE\n");
    printf("\n");
    printf("#   Simple Commands\n");
    printf("-----------------------------------------------------------------\n");

    for (int i = 0; i < _numberOfSimpleCommands; i++)
    {
        printf("  %-3d ", i);
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++)
        {
            printf("\"%s\" \t", _simpleCommands[i]->_arguments[j]);
        }
        printf("\n");
    }

    printf("\n\n");
    printf("  Output       Input        Error        Err&Out       Background\n");
    printf("  ------------ ------------ ------------ ------------ ------------\n");
    printf("  %-12s %-12s %-12s %-12s %-12s\n", _outFile ? _outFile : "default",
           _inputFile ? _inputFile : "default", _errFile ? _errFile : "default",
           _out_error == 1 ? _errFile : "default",
           _background ? "YES" : "NO");
    printf("\n\n");
}

void Command::execute()
{
    if (_numberOfSimpleCommands == 0) {
        clear();
        return;
    }

    print();

    if (strcmp(_simpleCommands[0]->_arguments[0], "exit") == 0) {
        printf("Good bye!!\n");
        if (logFile) {
            fclose(logFile);
        }
        exit(0);
    }

    if (strcmp(_simpleCommands[0]->_arguments[0], "cd") == 0) {
        const char* dir;
        if (_simpleCommands[0]->_numberOfArguments > 1) {
            dir = _simpleCommands[0]->_arguments[1];
        } else {
            dir = getenv("HOME");
        }

        printf("Changing to directory '%s'\n", dir);
        if (chdir(dir) != 0) {
            perror("cd failed");
        } else {
            char cwd[1024];
            if (getcwd(cwd, sizeof(cwd)) != NULL) {
                printf("You are now in %s\n", cwd);
            }
        }
        clear();
        prompt();
        return;
    }

    int defaultin = dup(0);
    int defaultout = dup(1);
    int defaulterr = dup(2);

    int fdin;
    if (_inputFile) {
        fdin = open(_inputFile, O_RDONLY);
        if (fdin < 0) {
            perror("open input file");
            clear();
            prompt();
            return;
        }
    } else {
        fdin = dup(defaultin);
    }

    int fdout;
    int ret;

    for (int i = 0; i < _numberOfSimpleCommands; i++) {
        dup2(fdin, 0);
        close(fdin);

        if (i == _numberOfSimpleCommands - 1) {
            if (_outFile) {
                int flags = O_WRONLY | O_CREAT;
                if (_append) {
                    flags |= O_APPEND;
                } else {
                    flags |= O_TRUNC;
                }
                fdout = open(_outFile, flags, 0666);
                if (fdout < 0) {
                    perror("open output file");
                    exit(1);
                }
            } else {
                fdout = dup(defaultout);
            }
        } else {
            int fdpipe[2];
            pipe(fdpipe);
            fdout = fdpipe[1];
            fdin = fdpipe[0];
        }

        dup2(fdout, 1);
        close(fdout);

        if (_errFile && i == _numberOfSimpleCommands - 1) {
            int fderr = open(_errFile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
            if (fderr < 0) {
                perror("open error file");
                exit(1);
            }
            dup2(fderr, 2);
            close(fderr);
        }

        ret = fork();
        if (ret == 0) {
            execvp(_simpleCommands[i]->_arguments[0], _simpleCommands[i]->_arguments);
            perror("execvp");
            exit(1);
        }
    }

    dup2(defaultin, 0);
    dup2(defaultout, 1);
    dup2(defaulterr, 2);
    close(defaultin);
    close(defaultout);
    close(defaulterr);

    if (!_background) {
        waitpid(ret, NULL, 0);
    }

    if (logFile) {
        fprintf(logFile, "Command executed: %s\n", _simpleCommands[0]->_arguments[0]);
        fflush(logFile);
    }

    clear();
    prompt();
}

void Command::prompt()
{
    printf("myshell>");
    fflush(stdout);
}

Command Command::_currentCommand;
SimpleCommand *Command::_currentSimpleCommand;

int main()
{
    logFile = fopen("log.txt", "a");

    signal(SIGINT, sigint_handler);
    signal(SIGCHLD, sigchld_handler);

    Command::_currentCommand.prompt();

    std::string input;
    while (std::getline(std::cin, input)) {
        if (!input.empty()) {
            std::vector<Token> tokens = tokenize(input);
            parse(tokens);
        } else {
            Command::_currentCommand.prompt();
        }
    }

    if (logFile) {
        fclose(logFile);
    }

    return 0;
}
