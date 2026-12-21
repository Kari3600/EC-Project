#include "ProgramArgs.h"

#include <stdexcept>
#include <sstream>

static std::string stripOfQuotes(std::string text) {
    int size = text.size();
    if (text.at(0) == text.at(size-1)) {
        if (text.at(0) == '"' || text.at(0) == '\'') {
            return text.substr(1,size-2);
        }
    }
    return text;
}

static std::string stripLeadingDashes(std::string str) {
    str.erase(0, str.find_first_not_of('-'));
    return str;
}


bool ProgramArgs::contains(std::string name) {
    auto it = args.find(name);
    return (it != args.end());
}

const std::string ProgramArgs::get(int pos) {
    if (pos >= unnamedArgs.size()) {
        throw std::invalid_argument("expected at least " + std::to_string(pos+1) + " arguments, found " + std::to_string(unnamedArgs.size()));
    }
    return unnamedArgs[pos];
}

const std::string ProgramArgs::get(std::string name) {
    auto it = args.find(name);
    if (it == args.end()) {
        throw std::invalid_argument("argument '" + name + "' was expected but not found");
    }
    return it->second;
}

const std::string ProgramArgs::getOrDefault(int pos, std::string defaultValue) {
    if (pos >= unnamedArgs.size()) {
        return defaultValue;
    }
    return unnamedArgs[pos];
}

const std::string ProgramArgs::getOrDefault(std::string name, std::string defaultValue) {
    auto it = args.find(name);
    if (it == args.end()) {
        return defaultValue;
    }
    return it->second;
}

void ProgramArgs::buildArgs(std::vector<std::string>& vector) {
    for (auto i = vector.begin(); i != vector.end(); i++) {
        std::string arg = *i;
        if (arg[0] == '-') {
            std::string argName = stripLeadingDashes(arg);
            std::string argValue;
            if (++i == vector.end()) {
                argValue = "true";
            } else {
                std::string arg2 = *i;
                if (arg2[0] == '-') {
                    argValue = "true";
                    i--;
                } else {
                    argValue = stripOfQuotes(arg2);
                }
            }
            args[argName] = argValue;
        } else {
            unnamedArgs.push_back(stripOfQuotes(arg));
        }
    }
}



ProgramArgs::ProgramArgs(const std::string& str) {
    std::vector<std::string> result;
    std::istringstream iss(str);
    std::string token;

    while (iss >> token)
        result.push_back(token);
    
    buildArgs(result);
}

ProgramArgs::ProgramArgs(int argc, char* argv[]) {
    std::vector<std::string> result;
    result.reserve(argc);

    for (int i = 1; i < argc; ++i)
        result.emplace_back(argv[i]);
    
    buildArgs(result);
}

ProgramArgs::ProgramArgs(std::vector<std::string>& argvec) {
    buildArgs(argvec);
}