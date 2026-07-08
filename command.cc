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

void parse(std::vector<Token> &tokens)
{
    Command::_currentCommand.clear(); 
    SimpleCommand *currentSimpleCommand = new SimpleCommand();
    int outputRedirectionFlag = 0;
    Command::_currentCommand._background = 0;
    Command::_currentCommand._out_error = 0;
    Command::_currentCommand._append = 0;
    Command::_currentCommand._outFile = nullptr;
    Command::_currentCommand._inputFile = nullptr;
    Command::_currentCommand._errFile = nullptr;

    if (tokens[0].type == TOKEN_EOF) // No command entered in terminal. // Nothing happens.
    {
        delete currentSimpleCommand;
        Command::_currentCommand.clear();
        return;
    }
    for (int i = 0; i < tokens.size(); i++) // Iterate through all tokens (whole line entered in terminal).
    {
        Token token = tokens[i];
        switch (token.type)
        {
        case TOKEN_COMMAND: // A command.
            currentSimpleCommand->insertArgument(strdup(token.value.c_str()));
            break;
        case TOKEN_ARGUMENT: // An argument for the command.
            currentSimpleCommand->insertArgument(strdup(token.value.c_str()));
            break;
        case TOKEN_PIPE: // |
            Command::_currentCommand.insertSimpleCommand(currentSimpleCommand);
            currentSimpleCommand = new SimpleCommand();
            if (outputRedirectionFlag == 1)
            {
                delete currentSimpleCommand;
                Command::_currentCommand.clear();
                fprintf(stderr, "ERROR: can't have redirection before pipe\n");
                return;
            }
            break;
        case TOKEN_REDIRECT: // >
            if (i + 1 < tokens.size() && tokens[i + 1].type == TOKEN_ARGUMENT)
            {
                Command::_currentCommand._outFile = strdup(tokens[i + 1].value.c_str());
                Command::_currentCommand._append = 0;
                Command::_currentCommand._out_error = 0;
                if (outputRedirectionFlag == 1)
                {
                    delete currentSimpleCommand;
                    Command::_currentCommand.clear();
                    fprintf(stderr, "ERROR: multiple redirection operators\n");
                    return;
                }
                else
                {
                    outputRedirectionFlag = 1;
                }
                ++i;
            }
            else
            {
                delete currentSimpleCommand;
                Command::_currentCommand.clear();
                fprintf(stderr, "ERROR: filename expected after '>'\n");
                return;
            }
            break;
        case TOKEN_APPEND: // >>
            if (i + 1 < tokens.size() && tokens[i + 1].type == TOKEN_ARGUMENT)
            {
                Command::_currentCommand._outFile = strdup(tokens[i + 1].value.c_str());
                Command::_currentCommand._append = 1;
                Command::_currentCommand._out_error = 0;
                if (outputRedirectionFlag == 1)
                {
                    delete currentSimpleCommand;
                    Command::_currentCommand.clear();
                    fprintf(stderr, "ERROR: multiple redirection operators\n");
                    return;
                }
                else
                {
                    outputRedirectionFlag = 1;
                }
                ++i;
            }
            else
            {
                delete currentSimpleCommand;
                Command::_currentCommand.clear();
                fprintf(stderr, "ERROR: filename expected after '>>'\n");
                return;
            }
            break;
        case TOKEN_INPUT: // <
            if (i + 1 < tokens.size() && tokens[i + 1].type == TOKEN_ARGUMENT)
            {
                Command::_currentCommand._inputFile = strdup(tokens[i + 1].value.c_str());
                ++i;
            }
            else
            {
                delete currentSimpleCommand;
                Command::_currentCommand.clear();
                fprintf(stderr, "ERROR: filename is expected after '<'\n");
                return;
            }
            break;
        case TOKEN_BACKGROUND: // &
            Command::_currentCommand._background = 1;
            break;
        case TOKEN_ERROR: // 2>
            if (i + 1 < tokens.size() && tokens[i + 1].type == TOKEN_ARGUMENT)
            {
                Command::_currentCommand._errFile = strdup(tokens[i + 1].value.c_str());
                Command::_currentCommand._out_error = 0;
                Command::_currentCommand._append = 0;
                ++i;
            }
            else
            {
                delete currentSimpleCommand;
                Command::_currentCommand.clear();
                fprintf(stderr, "ERROR: filename is expected after '2>'\n");
                return;
            }
            break;
        case TOKEN_REDIRECT_AND_ERROR: //>>&
            if (i + 1 < tokens.size() && tokens[i + 1].type == TOKEN_ARGUMENT)
            {
                Command::_currentCommand._outFile = strdup(tokens[i + 1].value.c_str());
                Command::_currentCommand._out_error = 1;
                Command::_currentCommand._append = 1;
                ++i;
                if (outputRedirectionFlag == 1)
                {
                    delete currentSimpleCommand;
                    Command::_currentCommand.clear();
                    fprintf(stderr, "ERROR: multiple redirection operators\n");
                    return;
                }
                else
                {
                    outputRedirectionFlag = 1;
                }
            }
            else
            {
                delete currentSimpleCommand;
                Command::_currentCommand.clear();
                fprintf(stderr, "ERROR: filename is expected after '>>&'\n");
                return;
            }
            break;
        case TOKEN_EOF: // End of tokens.
            break;
        default: 
            delete currentSimpleCommand;
            Command::_currentCommand.clear();
            fprintf(stderr, "ERROR: Unknown token: %s\n", token.value.c_str());
            return;
            break;
        }
    }
    if (currentSimpleCommand->_numberOfArguments > 0) // No pipe in the command line or last command after pipe.
    {
        Command::_currentCommand.insertSimpleCommand(currentSimpleCommand);
    }
    else // No command entered after operator.
    {
        delete currentSimpleCommand;
        Command::_currentCommand.clear();
        fprintf(stderr, "ERROR: no command entered after operator\n");
        return;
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
}

void Command::print()
{
    printf("\n\n");
    printf("              COMMAND TABLE                \n");
    printf("\n");
    printf("  #   Simple Commands\n");
    printf("  --- ----------------------------------------------------------\n");

    for (int i = 0; i < _numberOfSimpleCommands; i++)
    {
        printf("  %-3d ", i);
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++)
        {
            printf("\"%s\" \t", _simpleCommands[i]->_arguments[j]);
        }
    }

    printf("\n\n");
    printf("  Output       Input        Error        Err&Out       Background\n");
    printf("  ------------ ------------ ------------ ------------ ------------\n");
    printf("  %-12s %-12s %-12s %-12s %-12s\n", _outFile ? _outFile : "default",
           _inputFile ? _inputFile : "default", _errFile ? _errFile : "default", _out_error == 1 ? _errFile : "default", _background ? "YES" : "NO");
    printf("\n\n");
}

int log_fd = -1;

void Command::execute()
{
    print();
    if (strcmp(_simpleCommands[0]->_arguments[0], "exit") == 0)
    {
        printf("Good bye!!\n");
        exit(0);
    }

    if (strcmp(_simpleCommands[0]->_arguments[0], "cd") == 0)
    {
        const char *cdtarget;
        if (_simpleCommands[0]->_numberOfArguments > 1)
        {
            cdtarget = _simpleCommands[0]->_arguments[1];
            if (cdtarget != NULL)
            {
                printf("Changing to directory '%s'\n", cdtarget);
                int cdresult = chdir(cdtarget);
                if (cdresult != 0)
                {
                    perror("cd");
                }
                else
                {
                    printf("You are now in '%s'\n", cdtarget);
                }
            }
            else
            {
                fprintf(stderr, "myshell: cd: NULL argument\n");
            }
        }
        else
        {
            cdtarget = getenv("HOME");
            if (cdtarget == NULL)
            {
                fprintf(stderr, "myshell: cd: HOME not set\n");
            }
        }

        if (cdtarget != NULL)
            int cdresult = chdir(cdtarget);
        printf("Changing to directory '%s'\n", cdtarget);

        clear();
        return;
    }

    int default_in = dup(0);
    int default_out = dup(1);
    int default_err = dup(2);

    int pipearray[2 * (_numberOfSimpleCommands - 1)];

    for (int i = 0; i < _numberOfSimpleCommands - 1; i++)
    {
        if (pipe(pipearray + i * 2) < 0)
        {
            perror("pipe");
            clear();
            return;
        }
    }

    std::vector<pid_t> pids;
    pid_t pid;

    for (int i = 0; i < _numberOfSimpleCommands; i++)
    {
        pid = fork();
        if (pid < 0)
        {
            perror("fork");
            clear();
            return;
        }
        else if (pid == 0)
        {
            signal(SIGINT, SIG_DFL);

            if (i == 0 && _inputFile)
            {
                int inFile = open(_inputFile, O_RDONLY);
                if (inFile < 0)
                {
                    perror("open input file");
                    exit(1);
                }
                dup2(inFile, 0);
                close(inFile);
            }
            if (i == _numberOfSimpleCommands - 1)
            {
                if (_out_error)
                {
                    int outErrFile = open(_outFile, O_WRONLY | O_CREAT | O_APPEND, 0666);
                    if (outErrFile < 0)
                    {
                        perror("open output/error file");
                        exit(1);
                    }
                    dup2(outErrFile, 1);
                    dup2(outErrFile, 2);
                    close(outErrFile);
                }
                else
                {
                    if (_outFile)
                    {
                        int outFile;
                        if (_append)
                            outFile = open(_outFile, O_WRONLY | O_CREAT | O_APPEND, 0666);
                        else
                            outFile = open(_outFile, O_WRONLY | O_CREAT | O_TRUNC, 0666);

                        if (outFile < 0)
                        {
                            perror("open output file");
                            exit(1);
                        }
                        dup2(outFile, 1);
                        close(outFile);
                    }
                    if (_errFile)
                    {
                        int errFile = open(_errFile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                        if (errFile < 0)
                        {
                            perror("open error file");
                            exit(1);
                        }
                        dup2(errFile, 2);
                        close(errFile);
                    }
                }
            }
            if (i > 0)
            {
                dup2(pipearray[(i - 1) * 2], 0);
            }
            if (i < _numberOfSimpleCommands - 1)
            {
                dup2(pipearray[i * 2 + 1], 1);
            }

            for (int j = 0; j < 2 * (_numberOfSimpleCommands - 1); j++)
            {
                close(pipearray[j]);
            }

            execvp(_simpleCommands[i]->_arguments[0], _simpleCommands[i]->_arguments);

            if (errno == ENOENT)
            {
                fprintf(stderr, "%s: unknown command\n", _simpleCommands[i]->_arguments[0]);
            }
            else
            {
                perror(_simpleCommands[i]->_arguments[0]);
            }
            exit(1);
        }
        else
        {
            pids.push_back(pid);
        }
    }
    for (int i = 0; i < 2 * (_numberOfSimpleCommands - 1); i++)
    {
        close(pipearray[i]);
    }

    if (!_background)
    {
        for (size_t i = 0; i < pids.size(); i++)
        {
            waitpid(pids[i], NULL, 0);
            if (log_fd != -1) {
                char msg[64];
                int len = snprintf(msg, sizeof(msg), "Child process %d terminated.\n", (int)pids[i]);
                if (len > 0) {
                    write(log_fd, msg, len);
                }
            }
        }
    }

    dup2(default_in, 0);
    dup2(default_out, 1);
    dup2(default_err, 2);
    close(default_in);
    close(default_out);
    close(default_err);

    clear();
}

void Command::prompt()
{
    std::string input;
    while (true)
    {
        printf("myshell>");
        fflush(stdout);
        std::getline(std::cin, input);
        std::vector<Token> tokens = tokenize(input);
        parse(tokens);
    }
}


void sigchld_handler(int sig)
{
    (void)sig;
    pid_t pid;
    int saved_errno = errno;
    while ((pid = waitpid(-1, NULL, WNOHANG)) > 0) {
        if (log_fd != -1) {
            char msg[64];
            int len = snprintf(msg, sizeof(msg), "Child process %d terminated.\n", (int)pid);
            if (len > 0) {
                write(log_fd, msg, len);
            }
        }
    }
    errno = saved_errno;
}

Command Command::_currentCommand;

int main()
{
    log_fd = open("log.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (log_fd < 0) {
        perror("open log file");
    }
    signal(SIGINT, SIG_IGN);
    signal(SIGCHLD, sigchld_handler);
    Command::_currentCommand.prompt();
    if (log_fd != -1) {
        close(log_fd);
    }
    return 0;
}
