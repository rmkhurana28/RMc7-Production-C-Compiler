#include "OutputWriter.h"
#include <algorithm>
#include <iomanip>

using namespace std;

static string sanitizeSingleLine(const string& raw) {
    string clean;
    clean.reserve(raw.size());
    for (char ch : raw) {
        if (ch == '\n') clean += "\\n";
        else if (ch == '\r') clean += "\\r";
        else if (ch == '\t') clean += "\\t";
        else clean += ch;
    }
    return clean;
}

static string formatMacroBody(const vector<Token>& toks) {
    if (toks.empty()) return "(empty)";
    string body;
    for (size_t i = 0; i < toks.size(); i++) {
        if (i > 0 && toks[i].hasLeadingSpace) body += " ";
        body += sanitizeSingleLine(toks[i].data);
    }
    return body;
}

bool OutputWriter::writeRawTokens(const vector<Token>& rawTokens, ofstream& allOut) {
    ofstream rawOut("build/output/1_1_raw_tokens.txt");
    if (!rawOut.is_open()) return false;

    writeTokens(rawTokens, rawOut, "PHASE 1.1 - RAW TOKENS");
    writeTokens(rawTokens, allOut, "PHASE 1.1 - RAW TOKENS");
    allOut.flush();
    return true;
}

bool OutputWriter::writePreprocessorOutput(const unordered_map<string, vector<Token>>& defMap,
                                           const unordered_map<string, FuncMacroConfig>& funcDefMap,
                                           const vector<Token>& tokens,
                                           ofstream& allOut) {
    ofstream macroOut("build/output/0_1_macros.txt");
    if (!macroOut.is_open()) return false;

    ofstream prepOut("build/output/0_2_preprocessed_tokens.txt");
    if (!prepOut.is_open()) return false;

    writeMacros(defMap, funcDefMap, macroOut);
    writeTokens(tokens, prepOut, "PHASE 0.2 - PREPROCESSED TOKENS");

    writeMacros(defMap, funcDefMap, allOut);
    writeTokens(tokens, allOut, "PHASE 0.2 - PREPROCESSED TOKENS");
    allOut.flush();
    return true;
}

bool OutputWriter::writeParserOutput(ProgramNode* rootAST,
                                     const vector<StatementNode*>& statements,
                                     ofstream& allOut) {
    ofstream astOut("build/output/2_1_ast.txt");
    if (!astOut.is_open()) return false;

    if (rootAST != nullptr) {
        rootAST->printAST(astOut);
        rootAST->printAST(allOut);
    }
    printStatementsToFile(astOut, statements);
    printStatementsToFile(allOut, statements);
    allOut.flush();
    return true;
}

void OutputWriter::writeTokens(const vector<Token>& tokens, ostream& out, const string& title) {
    out << "========================================\n";
    out << "  " << title << "\n";
    out << "========================================\n";
    out << "Total Tokens: " << tokens.size() << "\n\n";
    out << left << setw(6) << "Idx"
        << " | " << setw(36) << "Location"
        << " | " << setw(22) << "Type"
        << " | " << setw(2) << "Sp"
        << " | Value\n";
    out << "-------+--------------------------------------+------------------------+----+--------------------\n";

    for (size_t i = 0; i < tokens.size(); i++) {
        const Token& tok = tokens[i];
        string loc = tok.fileName + ":" + to_string(tok.line) + ":" + to_string(tok.column);

        out << left << setw(6) << (i + 1)
            << " | " << setw(36) << loc
            << " | " << setw(22) << tokenTypeToString(tok.type)
            << " | " << setw(2) << (tok.hasLeadingSpace ? 1 : 0)
            << " | \"" << sanitizeSingleLine(tok.data) << "\"\n";
    }
    out << "\n";
}

void OutputWriter::writeMacros(const unordered_map<string, vector<Token>>& defMap,
                               const unordered_map<string, FuncMacroConfig>& funcDefMap,
                               ostream& out) {
    vector<string> objNames;
    objNames.reserve(defMap.size());
    for (const auto& [name, _] : defMap) objNames.push_back(name);
    sort(objNames.begin(), objNames.end());

    out << "========================================\n";
    out << "  PHASE 0.1A - OBJECT MACROS (defMap)\n";
    out << "========================================\n";
    out << "Total Object Macros: " << defMap.size() << "\n\n";
    out << left << setw(6) << "Idx"
        << " | " << setw(26) << "Name"
        << " | " << setw(6) << "Tokens"
        << " | Body\n";
    out << "-------+----------------------------+--------+----------------------------------------\n";

    for (size_t i = 0; i < objNames.size(); i++) {
        const string& name = objNames[i];
        const auto& macroTokens = defMap.at(name);

        out << left << setw(6) << (i + 1)
            << " | " << setw(26) << name
            << " | " << setw(6) << macroTokens.size()
            << " | " << formatMacroBody(macroTokens) << "\n";
    }
    out << "\n";

    vector<string> funcNames;
    funcNames.reserve(funcDefMap.size());
    for (const auto& [name, _] : funcDefMap) funcNames.push_back(name);
    sort(funcNames.begin(), funcNames.end());

    out << "========================================\n";
    out << "  PHASE 0.1B - FUNCTION MACROS (funcDefMap)\n";
    out << "========================================\n";
    out << "Total Function Macros: " << funcDefMap.size() << "\n\n";
    out << left << setw(6) << "Idx"
        << " | " << setw(30) << "Signature"
        << " | " << setw(6) << "Tokens"
        << " | Body\n";
    out << "-------+--------------------------------+--------+----------------------------------------\n";

    for (size_t i = 0; i < funcNames.size(); i++) {
        const string& name = funcNames[i];
        const auto& config = funcDefMap.at(name);

        string sig = name + "(";
        for (size_t j = 0; j < config.args.size(); j++) {
            if (j > 0) sig += ", ";
            sig += config.args[j];
        }
        if (config.isVariadic) {
            if (!config.args.empty()) sig += ", ";
            sig += "...";
        }
        sig += ")";

        out << left << setw(6) << (i + 1)
            << " | " << setw(30) << sig
            << " | " << setw(6) << config.tokList.size()
            << " | " << formatMacroBody(config.tokList) << "\n";
    }
    out << "\n";
}
