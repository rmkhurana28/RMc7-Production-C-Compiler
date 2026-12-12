#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <vector>
#include "Token.h"
#include <unordered_set>

using namespace std;

extern unordered_set<string> funcLikeMacroSet;

typedef struct LexerConfig{
    size_t currentPos;
    size_t currentLine;
    size_t currentColumn;
    string currentFile;    
    string currentFilePath;

    // adding soruce also in the lexerConfig
    string currentSource;
} LexerConfig;

typedef struct FuncMacroConfig{
    vector<string> args;
    vector<Token> tokList;

    bool isVariadic = false;

    bool operator==(const FuncMacroConfig& other) const {
        return isVariadic == other.isVariadic && args == other.args && tokList == other.tokList;
    }
    bool operator!=(const FuncMacroConfig& other) const {
        return !(*this == other);
    }
    
} FuncMacroConfig;

struct IfVal {
    unsigned long long val;
    bool isUnsigned;
};

class Lexer {
private:
    // string source; // entire code text
    
    // size_t currentPos; // current posistion of the pointor/index
    // size_t currentLine; // current line number
    // size_t currentColumn; // current column number in a line (resets everytime when a new line is countered)
    // string currentFile; // storing name of the file being tokenized

    vector<LexerConfig> lexerStack; 
    size_t lastAddedInLexerStackIndex = 0;
    int lineNumberOffset = 0;
    string fileNameHelper = "";
    vector<int> splicedLineCounts;
    size_t currentLogicalLine = 0;

    void advanceLine();
    
    char getCurrentChar(); // return character at current position    
    char getNextChar(); // return character at just next position
    
    void advanceOne(); // increment the current position pointor/index by 1    
    void advanceBy(int n); // increment the current position pointor/index by n

    char getCurrentCharAndAdvanceOne(); // increment the current position pointor/index by 1 and return the prev character
    char getNextCharAndAdvanceOne(); // increment the current position pointor/index by 1 and return the new character

    TokenType getTokenTypeOf(string data);

    void handleSingleComment();
    void handleMultiComment();

    string isTokenValidDefineName(const Token& token);

    bool isSingleCharToken(char c);

    Token evaluateAlphabetOrUnderScore(); // evalute token starting with alphabet (a-z) or (A-Z) or (_)
    Token evaluateNumber(); // evaluate token starting with number (0-9)

    Token evaluateSingleQuote(); // evalute '
    Token evaluateDoubleQuote(); // evalute "

    // # . , EOF ? ~ : ; ' " ( ) { } [ ] 
    Token evaluateSingleChar(); // evaluate tokens starting with single char token 

    Token evaluatePlus(); // evaluate token starting with PLUS (+)
    Token evaluateMinus(); // evaluate token starting with MINUS (-)
    Token evaluateStar(); // evaluate token starting with STAR (*)
    Token evaluateDivide(); // evaluate token starting with DIVIDE (/)
    Token evaluateMod(); // evaluate token starting with MOD (%)
    Token evaluateLesser(); // evaluate token starting with LESSER (<)
    Token evaluateGreater(); // evaluate token starting with GREATER (>)
    Token evaluateEqual(); // evaluate token starting with EQUAL (=)
    Token evaluateAnd(); // evaluate token starting with AND (&)
    Token evaluateOr(); // evaluate token starting with OR (|)
    Token evaluateBackSlash(); // evaluate token starting with BACKSLASH (\)
    Token evaluateNot(); // evaluate token starting with NOT (!)
    Token evaluatePowExp(); // evaluate token starting with EXP (^)
    

    

    void skipWhiteSpaces();    
    
public:
    Lexer(const string& sourceCode , const string& fileName);

    vector<Token> startTokenization();
    vector<Token> startPreprocessing(vector<Token>& tokens);

    vector<Token> handleDefine(vector<Token>& tokens , Token& currToken , size_t& evaluated);

    vector<Token> handleMacroIf(vector<Token>& parentTokens , size_t& evaluated , size_t currIndex);

    bool evaluateIfExpr(vector<Token>& parentTokens , size_t& currIndex);

    IfVal performEvaluation(vector<Token>& parentTokens , size_t& index , int currPrecedence);

    void ternarySkipHelper(vector<Token>& parentTokens , size_t& index , TokenType skipTillType);

    void extraSkipHelper(vector<Token>& parentTokens , size_t& index , int currPrecedenceLevel);

    int getPrecedenceCode(Token& myTok);

    IfVal performCalculation(IfVal left , IfVal right , Token& opTok);

    void convertToInt(Token& victimTok);

    void lineNumberNameHelper(int& lineNumberOffset , string& fileName , Token& victimTok);

    bool isBuiltInMacro(const string& name);
    Token expandBuiltInMacro(const Token& currTok , int lineNumberOffset , const string& fileNameHelper);

    bool isValuePartValid(vector<Token>& list);

    int indexOfStringIfExist(vector<string>& args , string value);

    TokenType isCombinedStringValid(string mergedStr);
};

#endif