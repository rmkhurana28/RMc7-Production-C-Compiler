#ifndef OUTPUTWRITER_H
#define OUTPUTWRITER_H

#include <vector>
#include <string>
#include <fstream>
#include <ostream>
#include <unordered_map>
#include "./lexer/Lexer.h"
#include "./parser/Parser.h"

using namespace std;

class OutputWriter {
public:
    static bool writeRawTokens(const vector<Token>& rawTokens, ofstream& allOut);
    static bool writePreprocessorOutput(const unordered_map<string, vector<Token>>& defMap,
                                        const unordered_map<string, FuncMacroConfig>& funcDefMap,
                                        const vector<Token>& tokens,
                                        ofstream& allOut);
    static bool writeParserOutput(ProgramNode* rootAST,
                                  const vector<StatementNode*>& statements,
                                  ofstream& allOut);

    static void writeTokens(const vector<Token>& tokens, ostream& out, const string& title = "TOKENIZATION OUTPUT");
    static void writeMacros(const unordered_map<string, vector<Token>>& defMap,
                            const unordered_map<string, FuncMacroConfig>& funcDefMap,
                            ostream& out);
};

#endif
