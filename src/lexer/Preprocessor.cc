#include "Lexer.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <stack>
#include <filesystem>
#include <ctime>
#include <cstdlib>
#include <climits>
#include <cctype>

using namespace std;

// hashmap to store values for the #define
unordered_map<string,vector<Token>> defMap; // used to store the obj macro
unordered_map<string, FuncMacroConfig> funcDefMap; // used to store the func macro 

unordered_set<string> pragmaOnceFiles; // helper for handling pragma 

// possible search paths for the #include cases
vector<string> includeSearchPaths = {

    // Linux Standard System Include Paths
    "/usr/include",
    "/usr/local/include",
    "/opt/include",
    "/opt/local/include",

    // Linux Multiarch Paths
    "/usr/include/x86_64-linux-gnu",
    "/usr/include/aarch64-linux-gnu",
    "/usr/include/arm-linux-gnueabihf",
    "/usr/include/i386-linux-gnu",
    
    // Linux GCC Internal Headers (stddef.h, stdarg.h, stdbool.h, limits.h)    
    "/usr/lib/gcc/x86_64-linux-gnu/14/include",
    "/usr/lib/gcc/x86_64-linux-gnu/13/include",
    "/usr/lib/gcc/x86_64-linux-gnu/12/include",
    "/usr/lib/gcc/x86_64-linux-gnu/11/include",
    "/usr/lib/gcc/x86_64-linux-gnu/10/include",
    "/usr/lib/gcc/x86_64-linux-gnu/14/include-fixed",
    "/usr/lib/gcc/x86_64-linux-gnu/13/include-fixed",
    "/usr/lib/gcc/x86_64-linux-gnu/12/include-fixed",

    // ARM Linux GCC Internal Headers (Raspberry Pi / ARM Servers)
    "/usr/lib/gcc/aarch64-linux-gnu/14/include",
    "/usr/lib/gcc/aarch64-linux-gnu/13/include",
    "/usr/lib/gcc/aarch64-linux-gnu/12/include",
    "/usr/lib/gcc/aarch64-linux-gnu/11/include",

    // Linux Clang/LLVM Builtin Headers
    "/usr/lib/clang/18/include",
    "/usr/lib/clang/17/include",
    "/usr/lib/clang/16/include",
    "/usr/lib/clang/15/include",
    
    // macOS Include Paths    
    "/opt/homebrew/include", // Apple Silicon Homebrew
    "/Library/Developer/CommandLineTools/usr/include",
    "/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include",
    "/Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk/usr/include", // Full Xcode
    
    // Windows (MSYS2 & MinGW) Include Paths    
    "C:/msys64/ucrt64/include",  // Modern MSYS2 UCRT64 
    "C:/msys64/mingw64/include", // MSYS2 MinGW64
    "C:/msys64/clang64/include", // MSYS2 Clang64
    "C:/msys64/mingw32/include", // MSYS2 MinGW32
    "C:/msys64/usr/include",     // MSYS2 POSIX
    "C:/mingw64/include",        // Standalone MinGW64
    "C:/mingw/include"           // Standalone MinGW32
};

// taking list of tokens as input and producing the final list of tokens after preprocessing
vector<Token> Lexer::startPreprocessing(vector<Token>& tokens){    

    // this vector will contain the final tokens after preprocessing
    vector<Token> processedTokens;
    
    // this is the index iterator of the vector of tokens
    size_t evaluated = 0;
    
    // used for goto 
    canContinueAgain:

    // copy the tokens blindly untill # or ID is found or any built-in macro(# for obv preprocessors, and ID for pre-defined macros, they are currently stored as ID in rawTokenStream, built-in for compiler-provided macros)
    
    /*
        addition: since the name of the #define can be anything, including some reserved keywords also, so we need to check if the token can be a valid #define name or not
        isTokenValidDefineName(tokens[evaluated]) == "" means the token can NOT be a #define name
    */
    while(evaluated < tokens.size() && tokens[evaluated].type != OP_HASH && tokens[evaluated].type != ID && isTokenValidDefineName(tokens[evaluated]) == ""){
        
        // add the token to the final tokenList
        processedTokens.push_back(tokens[evaluated]);

        // update the line number and file name
        lineNumberNameHelper(lineNumberOffset , fileNameHelper , processedTokens.back());        

        // iterate the index 
        evaluated++;
    }
    
    // bound checking    
    if(evaluated >= tokens.size()) return processedTokens;
    
    if(tokens[evaluated].type == OP_HASH && tokens[evaluated].column == 1){ // first token of the line is #

        // checking if # is the last token of the array and skiping it if it is
        if(evaluated+1 == tokens.size() || tokens[evaluated+1].line != tokens[evaluated].line){
            // # is last token in line (null directive), skip it
            
            // iterate the index
            evaluated++;

            // check tokens again
            goto canContinueAgain;
        }        

        // #include case
        else if(evaluated+1 < tokens.size() && tokens[evaluated+1].type == PREP_INCLUDE){ 

            // #include < case
            if(evaluated+2 < tokens.size() && tokens[evaluated+2].type == OP_LESS){
                // #include <fileName.h>                

                // check if thsi file is alr included, skip if yes                

                {
                    // extract the full filename between < and >
                    string filename = "";
                    size_t tempIdx = evaluated + 3;
                    while (tempIdx < tokens.size() && tokens[tempIdx].type != OP_GREATER && tokens[tempIdx].line == tokens[evaluated].line) {
                        filename += tokens[tempIdx++].data;
                    }

                    // token after it must be >
                    if(tempIdx >= tokens.size() || tokens[tempIdx].type != OP_GREATER){
                        cout << "Expected > here\n";
                        exit(1);
                    }

                    // look for the file from the hardcoded possible locations, and update found boolean
                    string newSource;
                    bool found = false;
                    string resolvedPath = "";
                    for (const string& path : includeSearchPaths) {
                        string fullPath = path + "/" + filename;
                        ifstream searchFile(fullPath);
                        if (searchFile.is_open()) {
                            stringstream buffer;
                            buffer << searchFile.rdbuf();
                            newSource = buffer.str();
                            searchFile.close();
                            error_code ec;
                            resolvedPath = filesystem::canonical(fullPath, ec).string();
                            if (ec) resolvedPath = fullPath;
                            found = true;
                            break;
                        }
                    }

                    // error and exit if file not found
                    if (!found) {
                        cout << "Include file not found: <" << filename << ">\n";
                        exit(1);
                    }

                    // skip if already marked with #pragma once                    
                    if (pragmaOnceFiles.count(resolvedPath) > 0) {
                        evaluated = tempIdx + 1; // skip past the closing '>'
                        goto canContinueAgain;
                    }

                    // check if this file is alr active in lexerStack to avoid circular include
                    for (size_t i = 0; i <= this->lastAddedInLexerStackIndex; i++) {
                        const string& stackPath = this->lexerStack[i].currentFilePath;
                        if ((!stackPath.empty() && stackPath == resolvedPath) || (stackPath.empty() && this->lexerStack[i].currentFile == filename)) {
                            evaluated = tempIdx + 1; // skip past the closing '>'
                            goto canContinueAgain;
                        }
                    }

                    // push to lexer stack and increment lexer stack index
                    lexerStack.push_back(LexerConfig{0, 1, 1, filename, resolvedPath, newSource});
                    this->lastAddedInLexerStackIndex++;

                    // run the tokenization and preprocessing of the filename that was in #include
                    vector<Token> newTokenList = this->startTokenization();

                    // store offset values
                    int savedLineOffset = lineNumberOffset;
                    string savedFileName = fileNameHelper;

                    // nullify before starting nested preprocessing
                    lineNumberOffset = 0;
                    fileNameHelper = "";

                    // start preprocessing on the new file
                    newTokenList = this->startPreprocessing(newTokenList);

                    // get the offset values back
                    lineNumberOffset = savedLineOffset;
                    fileNameHelper = savedFileName;

                    // pop finished header from lexer stack so unguarded headers can be included again
                    lexerStack.pop_back();
                    this->lastAddedInLexerStackIndex--;

                    // copy the tokens in the final tokenList
                    for(size_t i=0 ; i<newTokenList.size() ; i++){
                        processedTokens.push_back(newTokenList[i]);
                    }

                    // update evaluated for the current token list
                    evaluated = tempIdx+1;

                    // check tokens again
                    goto canContinueAgain;
                }
                
            } 
            
            // #include "
            else if(evaluated+2 < tokens.size() && tokens[evaluated+2].type == STRING_LITERAL){
                // #include "fileName.h"                

                // var potentially to hold the new source file raw (if found)
                string newSource;

                // get the filename
                string filename = tokens[evaluated+2].data; 

                // remove " from filename if needed
                if (filename.length() >= 2 && filename.front() == '"' && filename.back() == '"') {
                    filename = filename.substr(1, filename.length() - 2);
                }
                
                // booleon helper
                bool found = false;

                // file path helper
                string resolvedPath = "";

                // try to open relative to the currently active file's directory first
                if (this->lastAddedInLexerStackIndex < this->lexerStack.size()) {
                    const LexerConfig& currCfg = this->lexerStack[this->lastAddedInLexerStackIndex];
                    string activePath = currCfg.currentFilePath.empty() ? currCfg.currentFile : currCfg.currentFilePath;
                    filesystem::path parentDir = filesystem::path(activePath).parent_path();
                    if (!parentDir.empty()) {
                        string localPath = (parentDir / filename).string();
                        ifstream localFile(localPath);
                        if (localFile.is_open()) {
                            stringstream buffer;
                            buffer << localFile.rdbuf();
                            newSource = buffer.str();
                            localFile.close();
                            error_code ec;
                            resolvedPath = filesystem::canonical(localPath, ec).string();
                            if (ec) resolvedPath = localPath;
                            found = true;
                        }
                    }
                }

                // try to open the file directly from working directory
                if (!found) {
                    ifstream inFile(filename);
                    if (inFile.is_open()) {
                        stringstream buffer;
                        buffer << inFile.rdbuf();
                        newSource = buffer.str();
                        inFile.close();
                        error_code ec;
                        resolvedPath = filesystem::canonical(filename, ec).string();
                        if (ec) resolvedPath = filename;
                        found = true;
                    }
                }

                // try to find the file from includeSearchPaths
                if (!found) {
                    for (const string& path : includeSearchPaths) {
                        string fullPath = path + "/" + filename;
                        ifstream searchFile(fullPath);
                        if (searchFile.is_open()) {
                            stringstream buffer;
                            buffer << searchFile.rdbuf();
                            newSource = buffer.str();
                            searchFile.close();
                            error_code ec;
                            resolvedPath = filesystem::canonical(fullPath, ec).string();
                            if (ec) resolvedPath = fullPath;
                            found = true;
                            break;
                        }
                    }
                }

                // error and exit if file not found
                if (!found) {
                    cout << "Include file not found: \"" << filename << "\"\n";
                    exit(1);
                }

                // skip if already marked with #pragma once
                if (pragmaOnceFiles.count(resolvedPath) > 0) {
                    evaluated += 3;
                    goto canContinueAgain;
                }

                // check if this file is alr active in lexerStack to avoid circular include
                for (size_t i = 0; i <= this->lastAddedInLexerStackIndex; i++) {
                    const string& stackPath = this->lexerStack[i].currentFilePath;
                    if ((!stackPath.empty() && stackPath == resolvedPath) || (stackPath.empty() && this->lexerStack[i].currentFile == filename)) {
                        evaluated += 3;
                        goto canContinueAgain;
                    }
                }

                // push to lexer stack and increment lexerStack index
                lexerStack.push_back(LexerConfig{0, 1, 1, filename, resolvedPath, newSource});
                this->lastAddedInLexerStackIndex++;

                // perform tokenization and preprocessing on the new source
                vector<Token> newTokenList = this->startTokenization();
                
                // store offset values
                int savedLineOffset = lineNumberOffset;
                string savedFileName = fileNameHelper;

                // nullify before starting nested preprocessing
                lineNumberOffset = 0;
                fileNameHelper = "";

                // start preprocessing on the new file
                newTokenList = this->startPreprocessing(newTokenList);

                // get the offset values back
                lineNumberOffset = savedLineOffset;
                fileNameHelper = savedFileName;

                // pop finished header from lexer stack so unguarded headers can be included again
                lexerStack.pop_back();
                this->lastAddedInLexerStackIndex--;

                // copy the tokens in the final tokenList
                for(size_t i=0 ; i<newTokenList.size() ; i++){                                        
                    processedTokens.push_back(newTokenList[i]);
                }

                // update evaluated for the current token list
                evaluated += 3; // skipping " , STRING_LITERAL , "

                // check tokens again
                goto canContinueAgain;

                
            } else{ // unexpected token after #include
                cout << "Invalid token in preprocessing\n";
                exit(1);
            }
        }

        // #define case
        else if(evaluated+1 < tokens.size() && tokens[evaluated+1].type == PREP_DEFINE){             

            // bound checking and same line check
            if(evaluated+2 >= tokens.size() || tokens[evaluated+2].line != tokens[evaluated].line){
                cout << "Expected name after #define\n";
                exit(1);
            }

            // used to check the func define name validity 
            string fileKey = tokens[evaluated+2].filePath.empty() ? tokens[evaluated+2].fileName : tokens[evaluated+2].filePath; // get the unique file key
            string macroKey = fileKey + ":" + to_string(tokens[evaluated+2].line); // get the file macro key

            /*
                now, we have the fileKey and macroKey, so now we need to check if this func define or obj-define
                checked by using funcLikeMacroSet, which contains the macro names possible for funcMacro
            */
            
            // ID is in the funcLikeMacroSet, hence it is funcMacro
            if(funcLikeMacroSet.count(macroKey) > 0){ 
                // #define func(args) value

                // get the funcName (ID value)
                string funcNameValue = isTokenValidDefineName(tokens[evaluated+2]);

                // funcName is invalid
                if(funcNameValue == ""){
                    cout << "Preprocessing #define funcName error\n";
                    cout << "Preprocessing funcName is invalid\n";
                    exit(1);
                } 

                // func config to store properties of the funcDef
                FuncMacroConfig config;                
                
                // helper idx for lookup
                int idx = 1;

                // check if there are 0 parameters
                if(evaluated+4 < tokens.size() && tokens[evaluated+4].type == RPAREN){ // must be #define funcName()
                    idx++;

                    // dont count argument, skip them
                    goto skip_args;
                } 
                
                // check for variadic func 
                else if(evaluated+3+idx < tokens.size() && tokens[evaluated+3+idx].type == OP_DOT){ // . found                    

                    // check next tokens for variadic cond, if fail, error 
                    // must be ..)
                    if(evaluated+3+idx+3 >= tokens.size() || tokens[evaluated+3+idx+1].type != OP_DOT || tokens[evaluated+3+idx+2].type != OP_DOT || tokens[evaluated+3+idx+3].type != RPAREN){
                        cout << "Variadic macro func error\n";
                        exit(1);
                    }

                    // set func to be variadic in config
                    config.isVariadic = true;

                    // skip ...)
                    idx += 4;

                    // args completed, skip to next part
                    goto skip_args;
                }

                // keep evaluating tokens in the same line
                while(evaluated+3+idx < tokens.size() && tokens[evaluated+3+idx].line == tokens[evaluated+2].line){

                    // get and validate the argument name (ID value) 
                    string helperStr = isTokenValidDefineName(tokens[evaluated+3+idx]);

                    // go through all arguments counted alr and if helperStr alr exists, its dublicate error
                    for (const string& existingArg : config.args) {
                        if (existingArg == helperStr) {
                            cout << "Duplicate macro parameter: " << helperStr << "\n";
                            exit(1);
                        }
                    }

                    // helperStr validation failed
                    if(helperStr == ""){
                        cout << "Func Arg Error in macro\n";
                        exit(1);
                    }

                    // argument name is validate, add to argument list inside the config struct
                    config.args.push_back(helperStr);

                    // check if it has more arguments
                    if(evaluated+idx+4 < tokens.size() && tokens[evaluated+idx+4].type == COMMA) {

                        // Check if the token right after comma is '.'
                        if (evaluated+idx+5 < tokens.size() && tokens[evaluated+idx+5].type == OP_DOT) {
                            
                            // it is variadic func, next tokens must be ..)
                            if (evaluated+3+idx+5 >= tokens.size() || 
                                tokens[evaluated+3+idx+3].type != OP_DOT || 
                                tokens[evaluated+3+idx+4].type != OP_DOT || 
                                tokens[evaluated+3+idx+5].type != RPAREN) {
                                cout << "Variadic macro func error\n";
                                exit(1);
                            }

                            // set variadic as true
                            config.isVariadic = true;

                            idx += 6; // skips arg, comma, . . . and )

                            // arguments completed, break the while loop
                            break;
                        }

                        // skip current token and ,
                        idx += 2;

                        // evaluate further tokens
                        continue;
                    }                     

                    // it was the last argument
                    else if(evaluated+idx+4 < tokens.size() && tokens[evaluated+idx+4].type == RPAREN){
                        // skip current token and )
                        idx += 2;
                        break;
                    }                     

                    // syntax error, neither , nor )
                    else{                        
                        cout << "Func define parameter error\n";
                        exit(1);
                    }
                }

                // used for goto to skip further argument evaluation
                skip_args:

                /*
                    here, all the arguments have been evaluated and added to config.args
                */

                // add tokens in the value part if they are in the same line
                while(evaluated+idx+3 < tokens.size() && tokens[evaluated+idx+3].line == tokens[evaluated+2].line){
                    
                    // if __VA_ARGS__ is present and it is not variadic func, its syntax error
                    if(!config.isVariadic && tokens[evaluated+3+idx].data == "__VA_ARGS__"){
                        cout << "__VA_ARGS__ not allowed for non-variadic macro func decl\n";
                        exit(1);
                    }

                    // insert to value part of the config
                    config.tokList.push_back(tokens[evaluated+3+idx++]);
                }

                // check for dublicates now
                if(funcDefMap.count(funcNameValue) > 0){

                    // for dublicate, it must be exact same , if name is same but config is NOT same, its syntax error
                    if(config != funcDefMap[funcNameValue]){
                        cout << "Redefinition of fnc macro\n";
                        exit(1);
                    } 
                    else {
                        // it alr exists, just skip it
                        evaluated += 3 + idx;
                    }
                } 
                
                // func macro doesnt exist yet, add it
                else{
                    funcDefMap[funcNameValue] = config;
                    evaluated += 3 + idx; // skip tokens
                }

                // check tokens again
                goto canContinueAgain;
                
            }

            /*
                now, it is obj-macro
                // #define name value
            */                                    

            /*
                check if the name is valid to be used a define
                    if yes, this func will return the name as string
                    if no, this func will return ""
            */
            string nameValue = isTokenValidDefineName(tokens[evaluated+2]);

            // macro name is invalid
            if(nameValue == ""){
                cout << "Preprocessing #define name error\n";
                cout << "Preprocessing name is invalid\n";
                exit(1);
            }             
            
            // check if this is empty define
            if(evaluated+3 < tokens.size() && tokens[evaluated+3].line != tokens[evaluated+2].line){ // next token is in next line, means it is empty #define name
                // it is #define without value
                // #define name

                // check if it alr exists with something in value, if yes, show error, if not, add it
                if(defMap.count(nameValue) > 0){
                    if(!defMap[nameValue].empty()){
                        cout << "Redefinition (different) of " << nameValue << endl;
                        exit(1);
                    } 
                }

                // insert the defMap in the map, but keep the value vector as empty
                defMap[nameValue] = {};
                
                // skip # and define and name
                evaluated += 3;

                // check tokens again
                goto canContinueAgain;
            }

            // now it is #define name value

            // used as helper for lookup
            int nxtIdx = 1;

            // helper vector to store the value part of teh macro 
            vector<Token> helperVector;

            // keep inserting tokens of that line
            while(evaluated+2+nxtIdx < tokens.size() && tokens[evaluated+2+nxtIdx].line == tokens[evaluated+2].line){                
                // push token to the vector
                helperVector.push_back(tokens[evaluated+2+nxtIdx++]);
            }

            // check if the tokens added in the value part is valid or not
            if(!isValuePartValid(helperVector)){
                cout << "Value part is NOT valid\n";
                exit(1);
            }

            // check if the defName alr exists or not
            // if exists, it must have same value, if not, show the error
            if(defMap.count(nameValue) > 0){

                // this macro name alr exists and it is different re-definition , syntax error
                if(defMap[nameValue] != helperVector) {                
                    cout << "Redefinition (different) of " << nameValue << endl;
                    exit(1);
                } 
                
                // this macro name alr exists but it is same definition, just skip the tokens
                else{
                    evaluated += 2 + nxtIdx;

                    // check tokens again
                    goto canContinueAgain;
                }
            } 

            // now, nameValue doesnt alr exists in defMap, add it
            defMap[nameValue] = helperVector;

            // skip tokens accroidngly
            evaluated += 2 + nxtIdx;

            // check tokens again
            goto canContinueAgain;            
        }

        // #undef case
        else if(evaluated+1 < tokens.size() && tokens[evaluated+1].type == PREP_UNDEF){ 
            // remove the funcMacroName if it exists, if not, ignore and skip tokens

            // out of bounds error and same line check
            if(evaluated+2 >= tokens.size() || tokens[evaluated+2].line != tokens[evaluated].line){
                cout << "Expected macro name after #undef\n";
                exit(1);
            }

            // get name
            string removeName = tokens[evaluated+2].data;

            // remove name
            defMap.erase(removeName);

            // remove name
            funcDefMap.erase(removeName);

            // skip tokens
            evaluated += 3;

            // check tokens again
            goto canContinueAgain;
        }

        // #if / #ifdef / #ifndef case
        else if((evaluated+1 < tokens.size() && tokens[evaluated+1].type == PREP_IFDEF) ||
                (evaluated+1 < tokens.size() && tokens[evaluated+1].type == PREP_IF) ||
                (evaluated+1 < tokens.size() && tokens[evaluated+1].type == PREP_IFNDEF) ) {  
            

            if(evaluated+2 >= tokens.size()){
                cout << "Out of bounds error here\n";
                exit(1);
            }

            // called helper func to handle this
            vector<Token> mySecondArray = handleMacroIf(tokens , evaluated , evaluated+2);
            
            // add second vector (just returned) to the first vector
            addSecondAfterFirstVector(processedTokens,mySecondArray);            

            // check tokens again
            goto canContinueAgain;

        }

        // #pragma case
        else if(evaluated+1 < tokens.size() && tokens[evaluated+1].type == PREP_PRAGMA) { 

            // evaluate #pragma once
            if(evaluated+2 < tokens.size() && tokens[evaluated+2].line == tokens[evaluated].line &&
               tokens[evaluated+2].type == ID && tokens[evaluated+2].data == "once"){
                string fileKey = tokens[evaluated].filePath.empty() ? tokens[evaluated].fileName : tokens[evaluated].filePath;
                pragmaOnceFiles.insert(fileKey);
            }

            // ignore all other #pragma
            int pragmaLine = tokens[evaluated].line;
            while(evaluated < tokens.size() && tokens[evaluated].line == pragmaLine){
                evaluated++;
            }

            // check tokens again
            goto canContinueAgain;
        }

        // #error case
        else if(evaluated+1 < tokens.size() && tokens[evaluated+1].type == ID && tokens[evaluated+1].data == "error" && tokens[evaluated+1].line == tokens[evaluated].line){         
            // print error message and exit
            evaluated += 2;
            cout << "#error : ";
            while(evaluated < tokens.size() && tokens[evaluated].line == tokens[evaluated-1].line){
                cout << tokens[evaluated++].data << " ";
            }
            cout << endl;
            exit(1);
        }

        // #line directive case
        else if(evaluated+1 < tokens.size() && tokens[evaluated+1].type == ID && tokens[evaluated+1].data == "line"){ 

            // helper vector
            vector<Token> nextTokens;

            // helper idx store
            size_t helpIdx = evaluated+2;

            // get tokens of the entire line
            while(helpIdx < tokens.size() && tokens[helpIdx].line == tokens[helpIdx-1].line){
                nextTokens.push_back(tokens[helpIdx++]);
            }

            // do preprocessing on them
            nextTokens = startPreprocessing(nextTokens);

            // print if any syntax error
            if(nextTokens.empty() || nextTokens.size() > 2 || nextTokens[0].type != INT_LITERAL || (nextTokens.size() == 2 && nextTokens[1].type != STRING_LITERAL)){
                cout << "#line error\n";
                exit(1);
            }

            // check for more syntax errors

            for(char ch : nextTokens[0].data){
                if(!isdigit(static_cast<unsigned char>(ch))){ cout << "#line error\n"; exit(1); }
            }
            if(nextTokens[0].data.length() > 10){ cout << "#line error\n"; exit(1); }
            long long lineNum = stoll(nextTokens[0].data);
            if(lineNum < 1 || lineNum > 2147483647LL){ cout << "#line error\n"; exit(1); }

            // update the offset
            lineNumberOffset = static_cast<int>(lineNum - 1) - tokens[evaluated].line;
            if(nextTokens.size() == 2 && nextTokens[1].type == STRING_LITERAL){
                string fName = nextTokens[1].data;
                if(fName.length() >= 2 && fName.front() == '"' && fName.back() == '"'){
                    fName = fName.substr(1, fName.length() - 2);
                }

                // update the fileName helper
                fileNameHelper = fName;
            }

            // update the index
            evaluated = helpIdx;

            // check tokens again
            goto canContinueAgain;

        } 

        // unexpected token after # , it is syntax error
        else {
            cout << "Unexpected token after #\n";
            exit(1);
        }
    } 
    
    // built-in macro case
    else if(tokens[evaluated].type == ID && isBuiltInMacro(tokens[evaluated].data)){

        // expand it and push to processed token
        processedTokens.push_back(expandBuiltInMacro(tokens[evaluated], lineNumberOffset, fileNameHelper));

        // update the line and file offset
        lineNumberNameHelper(lineNumberOffset , fileNameHelper , processedTokens.back()); 

        // advance the index
        evaluated++;

        // check tokens again
        goto canContinueAgain;

    } 
    
    // obj/func macro expansion possible
    else if(isTokenValidDefineName(tokens[evaluated]) != ""){
        /* 
            now it can be a #define name, so we need to check if it is or not, 
                if it is not, add it to the processed tokens vector and move on
                if it is , then expand it accoridngly
        */

        // store the token 
        Token callSiteHelperToken = tokens[evaluated];

        // called helper func to handle this
        vector<Token> mySecondArray = handleDefine(tokens, tokens[evaluated] , evaluated);

        // update file and line offset for returned vector of tokens
        for(auto& each : mySecondArray){
            each.line = callSiteHelperToken.line;
            each.fileName = callSiteHelperToken.fileName;
            each.filePath = callSiteHelperToken.filePath;
            lineNumberNameHelper(lineNumberOffset , fileNameHelper , each);
        }

        // add second vector (just returned) to the first vector
        addSecondAfterFirstVector(processedTokens,mySecondArray);
        
        // check tokens again
        goto canContinueAgain;
        
    }     
    else{        
        // push this token to the processed tokens vector
        processedTokens.push_back(tokens[evaluated]);

        // update the line number and file name using offset
        lineNumberNameHelper(lineNumberOffset , fileNameHelper , processedTokens.back());

        // advance token
        evaluated++;

        // continue evaluated tokens
        goto canContinueAgain;
    }

    // return the final processed tokens array
    return processedTokens;
}

// func handling #define
vector<Token> Lexer::handleDefine(vector<Token>& tokens , Token& currToken , size_t& evaluated){
    
    // final vector of tokens that will be returned
    vector<Token> retVector;        
    
    // nested set helper to avoid infinite cycles
    static unordered_set<string> nested_set;

    // if alr exists in nested set,return
    if(nested_set.count(currToken.data) > 0) {
        // add to retVector        
        retVector.push_back(currToken);
        
        // advance the index
        evaluated++;
        
        // return the vector
        return retVector;
    }

    // obj-expansion case
    if((defMap.count(currToken.data) > 0 && funcDefMap.count(currToken.data) == 0)
        || (defMap.count(currToken.data) > 0 && funcDefMap.count(currToken.data) > 0 && (evaluated+1 < tokens.size() && tokens[evaluated+1].type != LPAREN))){
        
            
        // add to nested set
        nested_set.insert(currToken.data);
        
        /*
            it is in defMap and not in func def map, hence it is obj expansion          
            it is in defMap and also in func def map, but doesnt have ( just after name, hence it is obj expansion     
        */                                

        // for each token in the value part of the defMap, add to retVector
        for(auto repToken : defMap[currToken.data]){

            // updating line number, fileName and filePath
            repToken.line = currToken.line;
            repToken.fileName = currToken.fileName;
            repToken.filePath = currToken.filePath;

            // add to vector
            retVector.push_back(repToken);
        }

        // advance the token
        evaluated++;

        // Rescan the object-macro expansion (while currToken remains in nested_set)
        retVector = startPreprocessing(retVector);

        // update the leading space booleon
        if(!retVector.empty()) retVector[0].hasLeadingSpace = currToken.hasLeadingSpace;        
        
    } 
    
    // func-expansion case
    else if(defMap.count(currToken.data) == 0 && funcDefMap.count(currToken.data) > 0 && evaluated+1 < tokens.size() && tokens[evaluated+1].type == LPAREN) {
        // it is not in defMap, it is in func def map, and also has ( right after name (next token), hence it is func expansion           

        // int to keep track of brackets inside arguments
        int bracCount = 0;

        // copy the func config as helper
        auto configHelper = funcDefMap[currToken.data];
        
        // copy current token
        Token callSiteTok = currToken;
        
        // skip func name and opening (
        evaluated += 2; 

        // helper index for lookup
        int idx = 0;

        // vector to store the arguments in sequence
        vector<vector<Token>> replacement;

        // used for calculation of leading space
        vector<Token> argCommas;        

        // parse arguments till closing ) when bracCount is also 0
        while(evaluated+idx < tokens.size() && (tokens[evaluated+idx].type != RPAREN || bracCount != 0)){
            
            // helper vector to store multiple tokens 
            vector<Token> helperList;

            // keep adding till it is , or )
            while(evaluated+idx < tokens.size() && (tokens[evaluated+idx].type != COMMA || bracCount != 0) && (tokens[evaluated+idx].type != RPAREN || bracCount != 0)){

                // incremenet bracket count if it is (
                if(tokens[evaluated+idx].type == LPAREN) bracCount++;

                // decremenet bracket count if it is )
                if(tokens[evaluated+idx].type == RPAREN) bracCount--;
                
                // push token to helper list and increment the idx
                helperList.push_back(tokens[evaluated+idx++]);
            }

            // push helperList to replacment
            replacement.push_back(helperList);

            // clear helperList to be used again
            helperList.clear();

            // if next token is , evaluate further arguments
            if(evaluated+idx < tokens.size() && tokens[evaluated+idx].type == COMMA) {

                // added as helper for leadng space
                if(bracCount == 0) argCommas.push_back(tokens[evaluated+idx]);

                // skip ,
                idx++; 

                // fix for the last arg being empty
                if(evaluated+idx < tokens.size() && tokens[evaluated+idx].type == RPAREN && bracCount == 0) replacement.push_back({}); 
            }
            
        }

        // expected ) when the while loop ends
        if(evaluated+idx >= tokens.size() || tokens[evaluated+idx].type != RPAREN){
            cout << "Expected ) here now\n";
            exit(1);
        }

        // expected arg is 1, but given is 0, so add 1 manually as empty arg
        if(replacement.empty() && configHelper.args.size() == 1){            
            replacement.push_back({});
        }

        // skip closing )
        idx++; 

        // check argument count: exact match for normal macros, at least named arguments for variadic macros
        if(!configHelper.isVariadic){

            // expected same number of arguments
            if(replacement.size() != configHelper.args.size()){
                cout << "number of arguments not matching\n";
                exit(1);
            }
        } else {
            // expected minimum number of arguments
            if(replacement.size() < configHelper.args.size()){
                cout << "too few arguments for variadic macro\n";
                exit(1);
            }

            // count of expected args
            size_t namedCount = configHelper.args.size();

            // helper vector for varaidic arg calculation
            vector<Token> vaTokens;

            /*
                getting all the variadic args in positon
            */
            
            for(size_t k = namedCount; k < replacement.size(); k++){                
                if(k > namedCount){
                    Token commaTok = (k - 1 < argCommas.size()) ? argCommas[k - 1] : tokens[evaluated];
                    commaTok.type = COMMA;
                    commaTok.data = ",";
                    if(k - 1 >= argCommas.size()) commaTok.hasLeadingSpace = false;
                    vaTokens.push_back(commaTok);
                }

                for(const auto& tok : replacement[k]){
                    vaTokens.push_back(tok);
                }
            }

            replacement.resize(namedCount);
            replacement.push_back(vaTokens);
            configHelper.args.push_back("__VA_ARGS__");
        }

        // Pre-expand arguments used in normal substitutions before blocking currToken in nested_set
        vector<vector<Token>> expandedReplacement = replacement;
        vector<bool> needExpand(configHelper.args.size(), false);
        for(size_t i = 0; i < configHelper.tokList.size(); i++){
            bool isStringified = (i > 0 && configHelper.tokList[i-1].type == OP_HASH && !(i >= 2 && configHelper.tokList[i-2].type == OP_HASH));
            bool isLeftOfPaste = (i + 2 < configHelper.tokList.size() && configHelper.tokList[i+1].type == OP_HASH && configHelper.tokList[i+2].type == OP_HASH);
            bool isRightOfPaste = (i >= 2 && configHelper.tokList[i-1].type == OP_HASH && configHelper.tokList[i-2].type == OP_HASH);
            if(!isStringified && !isLeftOfPaste && !isRightOfPaste){
                int argIdx = indexOfStringIfExist(configHelper.args, configHelper.tokList[i].data);
                if(argIdx != -1) needExpand[argIdx] = true;
            }
        }
        for(size_t k = 0; k < configHelper.args.size(); k++){
            if(needExpand[k]) expandedReplacement[k] = startPreprocessing(expandedReplacement[k]); // do preprocessing if required
        }

        // insert to nested set
        nested_set.insert(currToken.data);

        // now we have the arguments saved in sequence in replacement, that is a vector of vector
        // now we will replace it if required

        // go through all tokens in value part and replace if arguments are matched
        for(size_t i=0 ; i<configHelper.tokList.size() ; i++){                        

            // single hash case, convert arg to string
            if(configHelper.tokList[i].type == OP_HASH && i+1 < configHelper.tokList.size() && indexOfStringIfExist(configHelper.args , configHelper.tokList[i+1].data) != -1){                

                // index of parameter needs to be replaced and also converted to string
                int helperIdx = indexOfStringIfExist(configHelper.args , configHelper.tokList[i+1].data);

                // added to add " in the myStr
                string myStr = "\"";

                // go through all corresponding index vector of tokens that needs to be replaced
                for(size_t j=0 ; j<replacement[helperIdx].size() ; j++){

                    // insert space if required
                    if(j > 0 && replacement[helperIdx][j].hasLeadingSpace){
                        myStr += " ";
                    }

                    // if it is not string literal, copy it directly
                    if(replacement[helperIdx][j].type != STRING_LITERAL && replacement[helperIdx][j].type != CHAR_LITERAL){
                        myStr += replacement[helperIdx][j].data;
                    } else{                        
                        // for string literal, copy character by character respecting the \ and " in the string                        
                                                                      
                        for(char& c : replacement[helperIdx][j].data){
                            if(c == '\\' || c == '\"'){ // if character is \ or " , add escaping sequence just before them
                                myStr += '\\';
                            } 
                            myStr += c;
                        }                        
                                                
                    }
                }
                
                // add closing "
                myStr += "\"";
                
                // generate new token and update it accordingly
                Token newTok = tokens[evaluated];
                newTok.type = STRING_LITERAL;
                newTok.data = myStr;
                newTok.hasLeadingSpace = configHelper.tokList[i].hasLeadingSpace;

                // push to retVector
                retVector.push_back(newTok);                

                i++; // for skiping 1 extra token, that is parameter name

                continue;
            } 

            // double hash case
            else if(i + 2 < configHelper.tokList.size() && configHelper.tokList[i+1].type == OP_HASH && configHelper.tokList[i+2].type == OP_HASH){
                // next token is ##, hence current token and the next token after ## will be merged
                
                /*
                    before we attach the 2 tokens together, need to check if they (as independent tokens) are matching some arg or not
                    if yes, then replace them first and then proceed to attach them
                    if not, ignore it                
                */

                // booleon to check if current evaluation is for chained hash or not
                bool chainedDoubleHash = false;
                
                // helper for leading space
                bool pasteLeadingSpace = configHelper.tokList[i].hasLeadingSpace;

                // str1 initialization
                // str1 to store the left side token of the ##
                string str1 = configHelper.tokList[i].data;
                
                workForChainedAgain:
                // str2 to store the right side token of the ##
                string str2 = configHelper.tokList[i+3].data;

                // helper vector to push tokens later after attaching the 2 tokens if obtained via arg matching and expansion in just-below block
                vector<Token> pushLater;

                // arg-match check
                {
                    // left idx as checker
                    int leftIdx = -1;

                    // skip if evaluation is for chained hash
                    if(!chainedDoubleHash) leftIdx = indexOfStringIfExist(configHelper.args , str1); 
                    
                    // get index of right token ID
                    int rightIdx = indexOfStringIfExist(configHelper.args , str2);
                
                    // none of them are argument, can safely skip this section
                    if(leftIdx == -1 && rightIdx == -1) goto notAnArg;

                    // if left token is arg, expand 
                    if(leftIdx != -1) {
                        // replace i(th) index token with the tokens of replacement at that index and treat the last index as the one that will be attached

                        // check for empty str1
                        if (replacement[leftIdx].empty()) str1 = "";
                        else{
                            for(size_t j=0 ; j<replacement[leftIdx].size() ; j++){

                                // this is the last token in the replacement list, this will be attached 
                                if(j == replacement[leftIdx].size()-1){                                                                        
                                    str1 = replacement[leftIdx][j].data;                                    
                                    continue;
                                }

                                // push to retVector
                                retVector.push_back(replacement[leftIdx][j]);                               
                                continue;
                            }
                        }                                                
                    }

                    // if right token is arg, expand
                    if(rightIdx != -1){
                        // replace i+3(rd) index token with the tokens of replacement at that index and treat the first index as the one that will be attached

                        // check for empty str2
                        if(replacement[rightIdx].empty()) str2 = "";
                        else{

                            // insert tokens to be pushed later after attaching both tokens
                            for(size_t j=replacement[rightIdx].size()-1 ; j>0 ; j--){                                          
                                pushLater.push_back(replacement[rightIdx][j]);
                                continue;
                            }
                            
                            // this is the first token in replacemnent list, this will be attached
                            str2 = replacement[rightIdx][0].data;
                        }                        
                    }
                }

                // used to skip expansion of tokens if not arg
                notAnArg:
                
                // store the data of token before ##
                string strMerge = str1;
                
                // add the data of token after ##
                strMerge += str2;

                /*
                    now, we need to validate this new strMerge to check if it is allowed string or not and what type is it and allocate it accordingly
                */

                // to store tokenType of merged token
                TokenType merTokType;

                // to store the new token
                Token newTok;

                // booleon to check if merged string is empty or not
                bool strMergerEmpty = strMerge.empty();
                
                // when combinaiton of ## is empty, skip the token
                if(strMergerEmpty){ 
                    goto skipTokenAddition; 
                }
                
                // if string is NOT empty, validate it
                merTokType = isCombinedStringValid(strMerge);

                // if string is invalid, print error
                if(merTokType == ERROR){
                    cout << "String combined wiht ## is NOT valid\n";
                    exit(1);
                }                 
                
                // update details of the new token
                newTok = tokens[evaluated];
                newTok.type = merTokType;
                newTok.data = strMerge;
                newTok.hasLeadingSpace = pasteLeadingSpace;

                // push to retVector
                retVector.push_back(newTok);
                
                // if tokens are there in pushLater vector, add them now
                while(!pushLater.empty()){                    
                    retVector.push_back(pushLater.back());
                    pushLater.pop_back();                  
                }

                // goto helper for empty merged token
                skipTokenAddition:


                i += 3; // skip 2 tokens to compensate (+1 will be alr done as part of for loop)
                
                // checking for chained ## case
                if(i+2 < configHelper.tokList.size() && configHelper.tokList[i+1].type == OP_HASH && configHelper.tokList[i+2].type == OP_HASH){                    
                    
                    // if merged token was empty, str1 needs to be empty before evaluating chained ## 
                    if(strMergerEmpty) str1 = "";
                    
                    // if not empty, then set the last token to be str1 and pop to avoid double tokens
                    else{                        
                        str1 = retVector.back().data;
                        retVector.pop_back();
                    }
                    
                    // mark chained double hash booleon as true
                    chainedDoubleHash = true;
                    
                    // evaluate again for chained hash case
                    goto workForChainedAgain;
                } else{
                    // set chained booleon as false
                    chainedDoubleHash = false;
                }
                continue;                    
                    
            } 
            
            // normal token case, now evaluate if it is arg or not
            else{
                
                // get the index for validation
                int index = indexOfStringIfExist(configHelper.args , configHelper.tokList[i].data);

                // this is not a argument
                if(index == -1){ 
                    
                    // generate token and add to retVector
                    Token bodyTok = configHelper.tokList[i];
                    bodyTok.line = callSiteTok.line;
                    bodyTok.fileName = callSiteTok.fileName;
                    bodyTok.filePath = callSiteTok.filePath;
                    retVector.push_back(bodyTok);                    
                } 
                
                // it is argument, replace the tokens now
                else{                    
                    // go through all tokens of corresponding pre-expanded argument
                    for(size_t j=0 ; j<expandedReplacement[index].size() ; j++){                                                
                        Token argTok = expandedReplacement[index][j];
                        if(j == 0) argTok.hasLeadingSpace = configHelper.tokList[i].hasLeadingSpace;
                        retVector.push_back(argTok);                        
                    }
                }
                continue;                
                                
            }

            
        }

        // update the index
        evaluated += idx;

        // Rescan the assembled body to expand any nested macro calls (while currToken blocks recursion)
        retVector = startPreprocessing(retVector);
        
        // helper to deal with leading space
        if(!retVector.empty()) retVector[0].hasLeadingSpace = currToken.hasLeadingSpace;

        // remove from nested set
        nested_set.erase(currToken.data);
        
        // return retVector
        return retVector;

    } 
    
    // it is just a simple token
    else{
        
        // push to retVector
        retVector.push_back(currToken);

        // advance the index
        evaluated++;

        // return retVector
        return retVector;
    }

    // remove from nested set
    nested_set.erase(currToken.data);

    // return retVector
    return retVector;
}

// used to validate the value part of obj-macro
bool Lexer::isValuePartValid(vector<Token>& list){
    // single # not allowed
    // double ## not allowed at extremes
    // consequtive double hashes #### not allowed without tokens bw them
    // __VA_ARGS__ and __VA_OPT__ not allowed
    
    for(size_t i=0 ; i<list.size() ; i++){
        
        if( (i == 0 && list[i].type == OP_HASH )||             // prevents # as first token, hence avoids ## at left-extreme
            (i == list.size()-1 && list[i].type == OP_HASH)){ // prevents # as last token, hence avoids ## at right-extreme         
                return false;
        }

        // if # is found, it mush be a ##
        if(list[i].type == OP_HASH){
            
            // return false if not ##
            if(list[i-1].type != OP_HASH && list[i+1].type != OP_HASH) return false; // no need to do boundary check since both extreme cases are alr covered

            // must not be a 3 or more consequtive hashes
            if(list[i-1].type == OP_HASH && list[i+1].type == OP_HASH) return false; // reject if left and right both are hashes

        }

        // these 2 are not allowed in obj-macro value part
        if(list[i].data == "__VA_ARGS__" || list[i].data == "__VA_OPT__") return false;
    }

    // value part validated, return true
    return true;
}

// return the index of value in the args vector
int Lexer::indexOfStringIfExist(vector<string>& args , string value){
    
    for(size_t i=0 ; i<args.size() ; i++){
        if(value == args[i]) return i; // return the index
    }

    // value not found, return -1
    return -1;
}

// func to check if the string merged via ## is valid or not
TokenType Lexer::isCombinedStringValid(string mergedStr){    

    // if merged string is empty, return ERROR
    /*
        empty string was alr checked before calling this func, but we had to add this check to match the pattern and sequence control
    */
    if(mergedStr.empty()) return ERROR;

    // get the token type of the merged string
    TokenType type = this->getTokenTypeOf(mergedStr);

    // Valid keywords, operators, delimiters, and preprocessor keywords
    if((type >= KEYWORD_INT && type <= KEYWORD_RESTRICT) ||
       (type >= OP_PLUS && type <= COMMA) ||
       (type >= PREP_INCLUDE && type <= PREP_PRAGMA)){
            return type;
    }

    // Identifiers: must be a strictly valid C identifier
    if(type == ID){        
        if(!isalpha(mergedStr[0]) && mergedStr[0] != '_') return ERROR;

        for(size_t i = 1; i < mergedStr.length(); i++){
            if(!isalnum(mergedStr[i]) && mergedStr[i] != '_') return ERROR;
        }
        return ID;
    }

    // Numbers: ensure all characters are valid numeric characters
    if(type == INT_LITERAL || type == FLOAT_LITERAL || type == DOUBLE_LITERAL){
        bool isHex = (mergedStr.length() > 2 && mergedStr[0] == '0' && (mergedStr[1] == 'x' || mergedStr[1] == 'X'));
        size_t start = isHex ? 2 : 0;

        for(size_t i = start; i < mergedStr.length(); i++){
            char c = mergedStr[i];
            if(isHex){
                if(!isxdigit(c) && c != '.' && c != 'p' && c != 'P' && 
                   c != 'u' && c != 'U' && c != 'l' && c != 'L' && c != 'f' && c != 'F') {
                    return ERROR;
                }
            } else {
                if(!isdigit(c) && c != '.' && c != 'e' && c != 'E' && 
                   c != 'u' && c != 'U' && c != 'l' && c != 'L' && c != 'f' && c != 'F' &&
                   c != '+' && c != '-') {
                    return ERROR;
                }
            }
        }
        return type;
    }

    // Character and string literals
    if(type == CHAR_LITERAL || type == STRING_LITERAL){
        return type;
    }

    return ERROR;
}

// function handling #if / #ifdef / #ifndef
vector<Token> Lexer::handleMacroIf(vector<Token>& parentTokens , size_t& evaluated , size_t currIndex){        

    // keeping record of nested level of #if / #ifdef / #ifndef inside the blocks itself
    int currNestedLevel = 0;

    // vector that will be returned
    vector<Token> retVector;
    
    // checking if the first block of the condition should be evaluated or not, depending on the directive used and the value of the expr 
    if( (evaluated+2 < parentTokens.size() && parentTokens[evaluated+1].type == PREP_IF && evaluateIfExpr(parentTokens , currIndex)) || // true if PREP is #if and expr returns true
        (evaluated+2 < parentTokens.size() && parentTokens[evaluated+1].type == PREP_IFDEF && (defMap.count(parentTokens[currIndex].data) > 0 || funcDefMap.count(parentTokens[currIndex].data) > 0 || isBuiltInMacro(parentTokens[currIndex].data))) || // true if PREP is #ifdef and  macro is defined
        (evaluated+2 < parentTokens.size() && parentTokens[evaluated+1].type == PREP_IFNDEF && (defMap.count(parentTokens[currIndex].data) == 0 && funcDefMap.count(parentTokens[currIndex].data) == 0 && !isBuiltInMacro(parentTokens[currIndex].data)))){ // true if PREP is #ifndef and macro is NOT defined        

        // skip the macro name if it is ifdef or ifndef
        if(parentTokens[evaluated+1].type != PREP_IF) currIndex++;        

        // keep adding tokens till #elif or #else or #endif, also respecting the nested level
        while(currIndex < parentTokens.size() && (currNestedLevel != 0 || (parentTokens[currIndex].type != PREP_ELSE && parentTokens[currIndex].type != PREP_ENDIF && parentTokens[currIndex].type != PREP_ELIF))){

            // nested level increasing if token is #if or #ifdef or #ifndef
            if(parentTokens[currIndex].type == PREP_IF || parentTokens[currIndex].type == PREP_IFDEF || parentTokens[currIndex].type == PREP_IFNDEF) currNestedLevel++;
                            
            // nested level decreases if token is #endif
            if(parentTokens[currIndex].type == PREP_ENDIF) currNestedLevel--;
            
            // push to the retVector, and advance the index
            retVector.push_back(parentTokens[currIndex++]);            
        }        

        // error if not exited properly
        if(currIndex == parentTokens.size()){
            cout << "Missing further tokens\n";
            exit(1);
        }

        // remove the extra # token that was added       
        if(!retVector.empty()) retVector.pop_back();  

        // now, skip all tokens till #endif
        while(currIndex < parentTokens.size() && (currNestedLevel != 0 || parentTokens[currIndex].type != PREP_ENDIF)){

            // nested level increasing if token is #if or #ifdef or #ifndef
            if(parentTokens[currIndex].type == PREP_IF || parentTokens[currIndex].type == PREP_IFDEF || parentTokens[currIndex].type == PREP_IFNDEF) currNestedLevel++;
                            
            // nested level decreases if token is #endif
            if(parentTokens[currIndex].type == PREP_ENDIF) currNestedLevel--;

            // advance the index
            currIndex++;      
        }

        // error if not exited properly
        if(currIndex >= parentTokens.size() || parentTokens[currIndex].type != PREP_ENDIF){
            cout << "Syntax issue here\n";
            exit(1);
        }

        // set evaluated to the next token after #endif
        evaluated = currIndex + 1;

        // do preprocessing on the block 
        retVector = startPreprocessing(retVector);

    } else{
        /*
            here, this else means the first if cond was not true
            so, now check if there is #elif or #else or it directly ends with #endif
        */

        // helper to evaluate further blocks if needed
        comeBack:

        // skip tokens till #elif or #else or #endif, also respecting the nested level
        while(currIndex < parentTokens.size() && (currNestedLevel != 0 || (parentTokens[currIndex].type != PREP_ELSE && parentTokens[currIndex].type != PREP_ENDIF && parentTokens[currIndex].type != PREP_ELIF))){

            // nested level increasing if token is #if or #ifdef or #ifndef
            if(parentTokens[currIndex].type == PREP_IF || parentTokens[currIndex].type == PREP_IFDEF || parentTokens[currIndex].type == PREP_IFNDEF) currNestedLevel++;
                            
            // nested level decreases if token is #endif
            if(parentTokens[currIndex].type == PREP_ENDIF) currNestedLevel--;

            // advance the index
            currIndex++;          
        }

        // if the next block starts from #elif
        if(currIndex < parentTokens.size() && parentTokens[currIndex].type == PREP_ELIF){
            // check the cond 
                // if it is true, evaluate this block
                // if not go back to finding the next #elif or #else or #endif

            // set currIndex to first token of expr
            currIndex++; 
            
            // if the expresession is true
            if(evaluateIfExpr(parentTokens , currIndex)){                

                // keep adding tokens till #elif or #else or #endif
                while(currIndex < parentTokens.size() && (currNestedLevel != 0 || (parentTokens[currIndex].type != PREP_ELSE && parentTokens[currIndex].type != PREP_ENDIF && parentTokens[currIndex].type != PREP_ELIF))){

                    // nested level increasing if token is #if or #ifdef or #ifndef
                    if(parentTokens[currIndex].type == PREP_IF || parentTokens[currIndex].type == PREP_IFDEF || parentTokens[currIndex].type == PREP_IFNDEF) currNestedLevel++;

                    // nested level decreases if token is #endif
                    if(parentTokens[currIndex].type == PREP_ENDIF) currNestedLevel--;

                    // add token to retVector and advance the index
                    retVector.push_back(parentTokens[currIndex++]);            
                }        

                // error if not exited properly
                if(currIndex >= parentTokens.size()){
                    cout << "Expected closing tokens\n";
                    exit(1);
                }
            
                // remove the extra # token that was added  
                if(!retVector.empty()) retVector.pop_back(); 

                // now, skip all tokens till #endif
                while(currIndex < parentTokens.size() && (currNestedLevel != 0 || parentTokens[currIndex].type != PREP_ENDIF)){

                    // nested level increasing if token is #if or #ifdef or #ifndef
                    if(parentTokens[currIndex].type == PREP_IF || parentTokens[currIndex].type == PREP_IFDEF || parentTokens[currIndex].type == PREP_IFNDEF) currNestedLevel++;

                    // nested level decreases if token is #endif
                    if(parentTokens[currIndex].type == PREP_ENDIF) currNestedLevel--;

                    // advance the index
                    currIndex++;      
                }

                // error if not exited properly
                if(currIndex >= parentTokens.size() || parentTokens[currIndex].type != PREP_ENDIF){
                    cout << "Syntax issue here\n";
                    exit(1);
                }
            
                // set evaluated to the next token after #endif
                evaluated = currIndex + 1;
            
                // do preprocessing on the block 
                retVector = startPreprocessing(retVector);
            } 
            
            // expr is false, check for further blocks
            else{            
                // continue checking further blocks
                goto comeBack;
            }
        }

        // if the next block starts from #else
        else if(currIndex < parentTokens.size() && parentTokens[currIndex].type == PREP_ELSE){

            // advance the token 
            currIndex++;

            // keep adding tokens till #endif
            while(currIndex < parentTokens.size() && (currNestedLevel != 0 || parentTokens[currIndex].type != PREP_ENDIF)){

                // nested level increasing if token is #if or #ifdef or #ifndef
                if(parentTokens[currIndex].type == PREP_IF || parentTokens[currIndex].type == PREP_IFDEF || parentTokens[currIndex].type == PREP_IFNDEF) currNestedLevel++;

                // nested level decreases if token is #endif
                if(parentTokens[currIndex].type == PREP_ENDIF) currNestedLevel--;

                // add the token to retVector and advance the index
                retVector.push_back(parentTokens[currIndex++]);                            
            }

            // error if not exited properly
            if(currIndex >= parentTokens.size()){
                cout << "Syntax closing error\n";
                exit(1);
            }

            // remove the extra # token that was added    
            if(!retVector.empty()) retVector.pop_back(); 

            // set evaluated to the next token after #endif
            evaluated = currIndex + 1;

            // do preprocessing on the block 
            retVector = startPreprocessing(retVector);
        } 
        
        // if the next token is #endif
        else if (currIndex < parentTokens.size() && parentTokens[currIndex].type == PREP_ENDIF){
            // set evaluated to the next token after #endif
            evaluated = currIndex + 1;              
        } 
        
        // unknown token, syntax error
        else{
            cout << "Error is here\n";
            exit(1);
        }
    }

    // return the retVector
    return retVector;
}

// func to evaluate the expr of #if / #elif
bool Lexer::evaluateIfExpr(vector<Token>& parentTokens , size_t& currIndex){    

    // index saver helper
    size_t idx = currIndex;

    // helper vector to store tokens
    vector<Token> newTokens;

    // keep evaluating tokens on the same line
    while(idx < parentTokens.size() && parentTokens[idx].line == parentTokens[idx-1].line){

        // check for defined macro or defined(macro)
        if(parentTokens[idx].type == ID && parentTokens[idx].data == "defined"){

            // advance token
            idx++;

            // bound check
            if(idx >= parentTokens.size() || parentTokens[idx].line != parentTokens[idx-1].line){
                cout << "bound error if expr\n";
                exit(1);
            }

            // true if ( is there 
            bool parenFound = parentTokens[idx].type == LPAREN;

            // skip ( if present
            if(parenFound) idx++;

            // bound check
            if(idx >= parentTokens.size() || parentTokens[idx].line != parentTokens[idx-1].line){
                cout << "bound error if expr-2\n";
                exit(1);
            }

            // overwrite the tokenType to int
            parentTokens[idx].type = INT_LITERAL;

            // update the token data to be 1/0 depending if it is defined or not
            if(defMap.count(parentTokens[idx].data) > 0 || funcDefMap.count(parentTokens[idx].data) > 0 || isBuiltInMacro(parentTokens[idx].data)){
                parentTokens[idx].data = "1";
            } else{
                parentTokens[idx].data = "0";
            }
            newTokens.push_back(parentTokens[idx++]);

            // skip ) if ( was present
            if(parenFound){
                if(idx >= parentTokens.size() || parentTokens[idx].line != parentTokens[idx-1].line || parentTokens[idx].type != RPAREN){
                    cout << "bound error if expr-3\n";
                    exit(1);
                }
                idx++;
            }

        } else{

            // add token to vector if not ID or "defined"
            newTokens.push_back(parentTokens[idx++]);
        }
    }

    // perform preprocessing on the tokens collected
    newTokens = startPreprocessing(newTokens);

    // convert each token to int
    for(auto& each : newTokens){
        convertToInt(each);
    }

    /*
        so, now we have only integers and valid operators in the newTokens array

        operators are in precendence order:
        13) integers ( )
        12) + - ! ~ (unary)
        11) * / %
        10) + -
        09) >> <<
        08) < <= > >=
        07) == !=
        06) &
        05) ^
        04) |
        03) &&
        02) ||
        01) ? :
    */

    // helper index to pass to func
    size_t myIndex = 0;
    
    // update the index back
    currIndex = idx;
    
    // return the evaluated ans from this expr
    return performEvaluation(newTokens,myIndex,0).val != 0;    
}

// func to get the final value of the expr, mini recursive-decent parser 
IfVal Lexer::performEvaluation(vector<Token>& parentTokens , size_t& index , int currPrecedence){
    
    // helper stack
    static stack<TokenType> expectedStack;

    // initialized left
    IfVal left = {0ULL, false};

    // ( found, recursive case
    if(index < parentTokens.size() &&  parentTokens[index].type == LPAREN){

        // update expected stack
        expectedStack.push(RPAREN);

        // advance the index
        index++;

        // get the answer recrsively
        left = performEvaluation(parentTokens , index , 0); 

        // check for mising )
        if(index >= parentTokens.size() || parentTokens[index].type != RPAREN){
            cout << "expected ) here to close (\n";
            exit(1);
        }

        // skip )
        index++; 

        // pop ) from expected stack
        expectedStack.pop();
        
    } 
    
    // if token is unary
    else if(index < parentTokens.size() && (parentTokens[index].type == OP_PLUS || parentTokens[index].type == OP_MINUS || parentTokens[index].type == OP_NOT || parentTokens[index].type == OP_TILDE)) {
        
        // store the current tokenType
        TokenType& unaryOpTokenType = parentTokens[index++].type;        

        // get the value recursively
        left = performEvaluation(parentTokens , index , 12);

        // unary token is -
        if(unaryOpTokenType == OP_MINUS){
            left.val = 0ULL - left.val;
        } 
        
        // unary token is !
        else if(unaryOpTokenType == OP_NOT){
            left.val = (left.val == 0) ? 1ULL : 0ULL;
            left.isUnsigned = false;
        } 
        
        // unary token is ~
        else if(unaryOpTokenType == OP_TILDE){
            left.val = ~left.val;
        }

        // unary token is + (no-op)
        else if(unaryOpTokenType == OP_PLUS){
            // OP_PLUS does nothing to left
        }
        
        // unknown token, will never reach here btw 
        else{
            cout << "Unknown token found here\n";
            exit(1);
        }
        
    }

    // normal token, evaluate properly and set left
    else{
        const string& tokData = parentTokens[index++].data;
        bool isUnsigned = !tokData.empty() && tokData.back() == 'U';
        left = {stoull(tokData), isUnsigned};
    }

    
    // keep parsing untill end of tokens in the vector
    while(index < parentTokens.size()){

        // store the token
        Token& opTok = parentTokens[index];

        // ) found
        if(opTok.type == RPAREN){

            // ) was expected, return safely
            if(!expectedStack.empty() && expectedStack.top() == RPAREN){
                return left;
            } 
            
            // unknwon ) found
            else{
                cout << "Unexpected ) in preprocessor\n";
                exit(1);
            }
        }

        // : found
        if(opTok.type == OP_COLON){

            // : was expected, return safely
            if(!expectedStack.empty() && expectedStack.top() == OP_COLON){
                return left;
            }             
            
            // unknown : found
            else{
                cout << "Unexpected : in preprocessor\n";
                exit(1);
            }
        }        

        // get precedence of next operator
        int nextPred = getPrecedenceCode(opTok);        

        // if next precedence is less or equal, return left
        if(nextPred <= currPrecedence) {
            return left;
        } 

        // special handling for ternary operator
        if(opTok.type == OP_QUESTION){
            
            // advance the token
            index++;

            /*
                now, we need to decide which branch to evlauate, depending on the value of left                
            */

            IfVal value;

            // left is true, hence evaluate left branch and skip right branch
            if(left.val){

                // add : to expectd stack
                expectedStack.push(OP_COLON);
                
                // get the value of left branch, will stop at :
                value = performEvaluation(parentTokens , index , 0);

                // bound and closing check
                if(index >= parentTokens.size() || parentTokens[index].type != OP_COLON){
                    cout << "Expected : here\n";
                    exit(1);
                }

                // skip :
                index++; 

                // add code to skip the next branch till EOF or current line ending 
                ternarySkipHelper(parentTokens , index , END_OF_FILE);

                expectedStack.pop();                   
            } 
            
            // left is false, hence skip left branch and evaluate right branch
            else{
                // add code to skip till the :
                ternarySkipHelper(parentTokens , index , OP_COLON);

                // bound and closing check
                if(index >= parentTokens.size() || parentTokens[index].type != OP_COLON){
                    cout << "Expected : here-2\n";
                    exit(1);
                }

                // skip :
                index++; 

                // get the value of right branch
                value = performEvaluation(parentTokens , index , 0);
            }                                                            

            // return value (acting as left)
            return value;
        }

        // advance the token
        index++;

        // bound and closing check
        if(index >= parentTokens.size()){
            cout << "Expected proper bound here\n";
            exit(1);
        }        

        // && case, evaluate right side only when left is true
        if(nextPred == 3){
            
            // if left is true, need to check more conditions, hence do NOT skip right side of && , and jump over the skip statements
            if(left.val) goto continueEvaluation;

            // set left as false
            left = {0ULL, false};

            // skip right side now, since entire expr is false anyways
            extraSkipHelper(parentTokens , index , 3);
            continue;
        } 

        // || case, evaluate right side only when left is false
        if(nextPred == 2){

            // if left is false, need to check more conditions, hence do NOT skip right side of || , and jump over the skip statements
            if(!left.val) goto continueEvaluation;

            // set left as true
            left = {1ULL, false};

            // skip rihgt side now, since entire expr is true anyways
            extraSkipHelper(parentTokens , index , 2);
            continue;
        }

        // helper to skip right side if required
        continueEvaluation:

        // get the right expr and continue evaluation
        IfVal right = performEvaluation(parentTokens , index , nextPred);

        // get the final result
        left = performCalculation(left , right, opTok);
    }
    
    // return left
    return left;
}

// helper func to skip specific tokens
void Lexer::extraSkipHelper(vector<Token>& parentTokens , size_t& index , int currPrecedenceLevel){

    // helper stack to track expected tokens
    stack<TokenType> myStack;

    // helper to store tokenType of the token
    TokenType currType;

    // initial next precedence (acting as MAX)
    int nextPred = 20;    

    // keep prasing tokens till end of line
    while(index < parentTokens.size() && parentTokens[index].line == parentTokens[index-1].line){

        // store the token type of current token
        currType = parentTokens[index].type;
        
        if(myStack.empty()){

            // if myStack is empty and token is ) or : break and return
            if(currType == RPAREN || currType == OP_COLON){
                break;
            } 

            // get the precedence of the next token
            nextPred = getPrecedenceCode(parentTokens[index]);       

            // break and return if next pred is valid (!= -1) and less or equal
            if(nextPred != -1 && nextPred <= currPrecedenceLevel) break;
        }                         

        // advance the index
        index++;

        // push ( to stack for marking that we are inside it
        if(currType == LPAREN) myStack.push(LPAREN);
    
        // push ? to stack for marking that we are inside it
        if(currType == OP_QUESTION) myStack.push(OP_QUESTION);

        
        if(currType == RPAREN) {

            // error if ) is found wihtout ( being there on top of stack
            if(myStack.empty() || myStack.top() != LPAREN){
                cout << "extra skip bug-1\n";
                exit(1);
            } else 
                // pop top if ) was expected
                myStack.pop();
        }

        if(currType == OP_COLON){

            // error if : is found wihtout ? being there on top of stack
            if(myStack.empty() || myStack.top() != OP_QUESTION){
                cout << "extra skip bug-2\n";
                exit(1);
            } else 
                // pop top if : was expected                
                myStack.pop();
        }
    }

    // skipping done, return
    return;
}

// helper func to skip ternary branch tokens
void Lexer::ternarySkipHelper(vector<Token>& parentTokens , size_t& index , TokenType skipTillType){

    // helper stack to track expected tokens
    stack<TokenType> myStack;
    
    // helper to store tokenType of the token
    TokenType currType;

    // stop when stop token type is reached and stack is empty
    while((index < parentTokens.size() && parentTokens[index].line == parentTokens[index-1].line) && (parentTokens[index].type != skipTillType || !myStack.empty())){

        // stop at outer ) or : when skipping to end of ternary branch
        if(skipTillType == END_OF_FILE && myStack.empty() && (parentTokens[index].type == RPAREN || parentTokens[index].type == OP_COLON)){
            break;
        }
        
        // get the tokenType and advance the index
        currType = parentTokens[index++].type;

        // push ( to stack for marking that we are inside it
        if(currType == LPAREN) myStack.push(LPAREN);

        // push ? to stack for marking that we are inside it
        if(currType == OP_QUESTION) myStack.push(OP_QUESTION);

        if(currType == RPAREN) {
            
            // error if ) is found wihtout ( being there on top of stack
            if(myStack.empty() || myStack.top() != LPAREN){
                cout << "Ternary skip stack error-1\n";
                exit(1);
            } else 
                // pop top if ) was expected
                myStack.pop();
        }

        if(currType == OP_COLON){
            // error if : is found wihtout ? being there on top of stack
            if(myStack.empty() || myStack.top() != OP_QUESTION){
                cout << "Ternary skip stack error-2\n";
                exit(1);
            } else 
                // pop top if : was expected        
                myStack.pop();
        }

    }
    
    // error if stack not empty in the end
    if(!myStack.empty()){
        cout << "Possible bound issue\n";
        exit(1);
    }
    
    // skipping complete, return
    return;
}

// return the precedence code for current token
int Lexer::getPrecedenceCode(Token& myTok){
    switch(myTok.type){
        case OP_STAR:
        case OP_SLASH:
        case OP_PERCENT:
            return 11;

        case OP_PLUS:
        case OP_MINUS:
            return 10;

        case OP_LSHIFT:
        case OP_RSHIFT:
            return 9;

        case OP_LESS:
        case OP_LESS_EQ:
        case OP_GREATER:
        case OP_GREATER_EQ:
            return 8;

        case OP_EQ_EQ:
        case OP_NOT_EQ:
            return 7;

        case OP_AND:
            return 6;

        case OP_XOR:
            return 5;

        case OP_OR:
            return 4;

        case OP_AND_AND: 
            return 3;

        case OP_OR_OR:
            return 2;

        case OP_QUESTION:
            return 1;

        default:
            return -1;
    }
}

// evaluate left and right and return final answer
IfVal Lexer::performCalculation(IfVal left , IfVal right , Token& opTok){
    bool isUns = left.isUnsigned || right.isUnsigned;
    long long sLeft = static_cast<long long>(left.val);
    long long sRight = static_cast<long long>(right.val);

    switch(opTok.type){
        case OP_STAR:       return {left.val * right.val, isUns};
        case OP_SLASH:
            if(right.val == 0){ cout << "Division by zero in #if expression\n"; exit(1); }
            if(isUns) return {left.val / right.val, true};
            if(sLeft == LLONG_MIN && sRight == -1) return {static_cast<unsigned long long>(LLONG_MIN), false};
            return {static_cast<unsigned long long>(sLeft / sRight), false};
        case OP_PERCENT:
            if(right.val == 0){ cout << "Modulo by zero in #if expression\n"; exit(1); }
            if(isUns) return {left.val % right.val, true};
            if(sLeft == LLONG_MIN && sRight == -1) return {0ULL, false};
            return {static_cast<unsigned long long>(sLeft % sRight), false};

        case OP_PLUS:       return {left.val + right.val, isUns};
        case OP_MINUS:      return {left.val - right.val, isUns};

        case OP_LSHIFT:
            if((!right.isUnsigned && sRight < 0) || right.val >= 64){ cout << "Invalid shift count in #if expression\n"; exit(1); }
            return {left.val << right.val, left.isUnsigned};
        case OP_RSHIFT:
            if((!right.isUnsigned && sRight < 0) || right.val >= 64){ cout << "Invalid shift count in #if expression\n"; exit(1); }
            return {left.isUnsigned ? (left.val >> right.val) : static_cast<unsigned long long>(sLeft >> right.val), left.isUnsigned};

        case OP_LESS:       return {(isUns ? (left.val < right.val) : (sLeft < sRight)) ? 1ULL : 0ULL, false};
        case OP_LESS_EQ:    return {(isUns ? (left.val <= right.val) : (sLeft <= sRight)) ? 1ULL : 0ULL, false};
        case OP_GREATER:    return {(isUns ? (left.val > right.val) : (sLeft > sRight)) ? 1ULL : 0ULL, false};
        case OP_GREATER_EQ: return {(isUns ? (left.val >= right.val) : (sLeft >= sRight)) ? 1ULL : 0ULL, false};

        case OP_EQ_EQ:      return {(left.val == right.val) ? 1ULL : 0ULL, false};
        case OP_NOT_EQ:     return {(left.val != right.val) ? 1ULL : 0ULL, false};

        case OP_AND:        return {left.val & right.val, isUns};
        case OP_XOR:        return {left.val ^ right.val, isUns};
        case OP_OR:         return {left.val | right.val, isUns};

        case OP_AND_AND:    return {((left.val != 0) && (right.val != 0)) ? 1ULL : 0ULL, false};
        case OP_OR_OR:      return {((left.val != 0) || (right.val != 0)) ? 1ULL : 0ULL, false};

        default:
            cout << "Invalid operator in #if expression: " << opTok.data << "\n";
            exit(1);
    }
}

// convert token to int token
void Lexer::convertToInt(Token& victimTok){
    if((victimTok.type >= OP_PLUS && victimTok.type <= OP_RSHIFT) ||
       victimTok.type == OP_QUESTION || victimTok.type == OP_COLON ||
       victimTok.type == LPAREN || victimTok.type == RPAREN){
        return;
    }

    long long val = 0;

    if(victimTok.type == INT_LITERAL){
        string numStr = victimTok.data;
        bool isUnsigned = false;
        while(!numStr.empty() && (numStr.back() == 'u' || numStr.back() == 'U' || numStr.back() == 'l' || numStr.back() == 'L')){
            if(numStr.back() == 'u' || numStr.back() == 'U') isUnsigned = true;
            numStr.pop_back();
        }
        unsigned long long uval = stoull(numStr, nullptr, 0);
        if(uval > static_cast<unsigned long long>(LLONG_MAX)) isUnsigned = true;
        victimTok.data = isUnsigned ? (to_string(uval) + "U") : to_string(static_cast<long long>(uval));
        return;
    } else if(victimTok.type == CHAR_LITERAL){
        string inner = victimTok.data.size() >= 2 ? victimTok.data.substr(1, victimTok.data.size() - 2) : "";
        if(inner.empty()){
            cout << "Invalid character literal in #if expression\n";
            exit(1);
        }
        unsigned int acc = 0;
        int charCount = 0;
        size_t i = 0;
        while(i < inner.size()){
            unsigned int chVal = 0;
            if(inner[i] != '\\'){
                chVal = static_cast<unsigned char>(inner[i++]);
            } else if(++i >= inner.size()){
                cout << "Invalid character literal in #if expression\n";
                exit(1);
            } else if(inner[i] == 'x'){
                if(++i >= inner.size() || !isxdigit(static_cast<unsigned char>(inner[i]))){
                    cout << "Invalid hex escape in #if character literal\n";
                    exit(1);
                }
                while(i < inner.size() && isxdigit(static_cast<unsigned char>(inner[i]))){
                    char h = inner[i++];
                    chVal = ((chVal << 4) | (isdigit(static_cast<unsigned char>(h)) ? (h - '0') : (tolower(static_cast<unsigned char>(h)) - 'a' + 10))) & 0xFF;
                }
            } else if(inner[i] >= '0' && inner[i] <= '7'){
                for(int n = 0; n < 3 && i < inner.size() && inner[i] >= '0' && inner[i] <= '7'; n++){
                    chVal = (chVal << 3) | (inner[i++] - '0');
                }
                chVal &= 0xFF;
            } else {
                char esc = inner[i++];
                switch(esc){
                    case 'a': chVal = '\a'; break; case 'b': chVal = '\b'; break;
                    case 'f': chVal = '\f'; break; case 'n': chVal = '\n'; break;
                    case 'r': chVal = '\r'; break; case 't': chVal = '\t'; break;
                    case 'v': chVal = '\v'; break; default:  chVal = static_cast<unsigned char>(esc); break;
                }
            }
            acc = (acc << 8) | chVal;
            charCount++;
        }
        val = (charCount == 1) ? static_cast<long long>(static_cast<signed char>(acc)) : static_cast<long long>(static_cast<int>(acc));
    } else if(victimTok.type == ID){
        val = 0;
    } else{
        cout << "Invalid token in #if expression: " << victimTok.data << "\n";
        exit(1);
    }

    victimTok.type = INT_LITERAL;
    victimTok.data = to_string(val);

    return;
}

// func to update the line number and file name if required
void Lexer::lineNumberNameHelper(int& lineNumberOffset , string& fileName , Token& victimTok){    

    // update the line number
    victimTok.line += lineNumberOffset;

    // filename offset not present, return
    if(fileName == "") return;

    // update the file name
    victimTok.fileName = fileName;

    return;
}

// return if current string is built-in macro or not
bool Lexer::isBuiltInMacro(const string& name){
    return name == "__LINE__" || name == "__FILE__" ||
           name == "__DATE__" || name == "__TIME__" ||
           name == "__STDC__" || name == "__STDC_VERSION__" ||
           name == "__STDC_HOSTED__";
}

// func to deal with built-in macro
Token Lexer::expandBuiltInMacro(const Token& currTok , int lineNumberOffset , const string& fileNameHelper){
    Token res = currTok;

    if(currTok.data == "__LINE__"){
        res.type = INT_LITERAL;
        res.data = to_string(currTok.line + lineNumberOffset);
    } else if(currTok.data == "__FILE__"){
        string activeFile = fileNameHelper.empty() ? currTok.fileName : fileNameHelper;
        if(activeFile.length() >= 2 && activeFile.front() == '"' && activeFile.back() == '"'){
            activeFile = activeFile.substr(1, activeFile.length() - 2);
        }
        res.type = STRING_LITERAL;
        res.data = "\"" + activeFile + "\"";
    } else if(currTok.data == "__DATE__" || currTok.data == "__TIME__"){
        time_t now = time(nullptr);
        tm* localTm = localtime(&now);
        char buf[32] = {0};
        strftime(buf, sizeof(buf), currTok.data == "__DATE__" ? "%b %e %Y" : "%H:%M:%S", localTm);
        res.type = STRING_LITERAL;
        res.data = string("\"") + buf + "\"";
    } else if(currTok.data == "__STDC__"){
        res.type = INT_LITERAL;
        res.data = "1";
    } else if(currTok.data == "__STDC_VERSION__"){
        res.type = INT_LITERAL;
        res.data = "201710L";
    } else if(currTok.data == "__STDC_HOSTED__"){
        res.type = INT_LITERAL;
        res.data = "1";
    }

    return res;
}



