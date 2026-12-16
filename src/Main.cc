#include "./lexer/Lexer.h"
#include "./parser/Parser.h"
#include "OutputWriter.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>

extern unordered_map<string, vector<Token>> defMap;
extern unordered_map<string, FuncMacroConfig> funcDefMap;

using namespace std;

int main()
{
    ifstream file("tests/test_input.c");
    if (!file.is_open()) return 1;

    stringstream buffer;
    buffer << file.rdbuf();
    string sourceCode = buffer.str();
    file.close();

    filesystem::create_directories("build/output");

    ofstream allOutFile("build/output.txt");
    if (!allOutFile.is_open()) return 1;

    Lexer obj = Lexer(sourceCode, "test_input.c");

    // --- Phase 1: Lexical Analysis (Raw Tokenization) ---
    vector<Token> rawTokens = obj.startTokenization();
    if (!OutputWriter::writeRawTokens(rawTokens, allOutFile)) return 1;

    // --- Phase 0: Preprocessing ---
    vector<Token> tokens = obj.startPreprocessing(rawTokens);
    if (!OutputWriter::writePreprocessorOutput(defMap, funcDefMap, tokens, allOutFile)) return 1;

    // --- Phase 2: Syntax Analysis (Parser) ---
    // Parser is currently commented out; tests/test_input.c works for both preprocessor and parser.
    // To enable the parser and write build/output/2_1_ast.txt + append to build/output.txt:
    //   Uncomment the 2 lines below (startParsing + writeParserOutput).
    Parser myParser = Parser(tokens);
    myStack.push_back(GLOBAL); // manually push GLOBAL representing the starting point of phase-2

    ProgramNode* myRootAST = myParser.startParsing();
    if (!OutputWriter::writeParserOutput(myRootAST, myParser.getStatements(), allOutFile)) return 1;

    allOutFile.close();

    cout << "[OK] Done -> build/output/\n";
    return 0;
}
