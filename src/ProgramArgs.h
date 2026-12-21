#ifndef PROGRAM_ARGS_H
#define PROGRAM_ARGS_H

#include <vector>
#include <map>
#include <string>

class ProgramArgs {
    public:
        bool contains(std::string name);

        const std::string get(int pos);

        const std::string get(std::string name);

        const std::string getOrDefault(int pos, std::string defaultValue);

        const std::string getOrDefault(std::string name, std::string defaultValue);

        ProgramArgs(const std::string& str);

        ProgramArgs(int argc, char* argv[]);

        ProgramArgs(std::vector<std::string>& argvec);
    private:
        void buildArgs(std::vector<std::string>& vector);

        std::map<std::string, std::string> args;
        std::vector<std::string> unnamedArgs;
};

#endif