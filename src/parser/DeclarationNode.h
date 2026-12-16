#ifndef DECLARATIONNODE_H
#define DECLARATIONNODE_H

#include "ASTNode.h"
#include <vector>
#include <ostream>
#include "ExpressionNode.h"
#include "Helper.h"
using namespace std;

// Forward declarations
class ExpressionStatementNode;
class StatementNode;

// ============================================================================
// Abstract base class for all declaration nodes
// ============================================================================
class DeclarationNode : public ASTNode {
    friend class Parser;
public:
    virtual ~DeclarationNode() {}
    virtual void print(ostream& out, const string& indent = "") = 0; // Pure virtual print function
    
protected:
    DeclarationNode() {}
};

// ============================================================================
// DECLARATION NODE TYPES
// ============================================================================

class dataTypeHolder;
class varNameHolder;
class ParameterNode;

class Parser;  // Forward declaration

class VariableDeclarationNode : public DeclarationNode {
    friend class Parser;
private:
    dataTypeHolder varDeclType; // to store the decl type of the var
    varNameHolder varName; // to store the var name of the var
    
    bool isInit; // true if init, else false
    ExpressionNode* initExpr; // init expression

    bool isArray; // true if array, else false
    short unsigned arrDim; // dimensions of the array

public:
    VariableDeclarationNode(dataTypeHolder* type , varNameHolder* name , bool isInitBool , ExpressionNode* expr , bool isArr , short unsigned arrDimensions);
    ~VariableDeclarationNode() {}
    void print(ostream& out, const string& indent = "") override;
    void printParameters(ostream& out, const string& indent = "");
};

class FunctionDeclarationNode : public DeclarationNode {
    friend class Parser;
private:
    dataTypeHolder funcDeclType; // to store the return type of the func
    varNameHolder funcName; // to store the function name

    // storage to store parameters
    vector<ParameterNode> paramsArray; // array to store all the params

    bool isVariadic; // true if function accepts variable parameters [like int param1 , ...]

public:
    FunctionDeclarationNode(dataTypeHolder* retType, varNameHolder* name, vector<ParameterNode> params, bool isVar);
    ~FunctionDeclarationNode() {}
    void print(ostream& out, const string& indent = "") override;
};

class FunctionDefinitionNode : public DeclarationNode {
private:
    dataTypeHolder funcDefType; // to store the return type of the func
    varNameHolder funcName; // to store the function name

    // storage to store parameters
    vector<ParameterNode> paramsArray; // array to store all the params

    bool isVariadic; // true if function accepts variable parameters [like int param1 , ...]
    
    BlockExpressionNode* funcBody; // function body block

public:
    FunctionDefinitionNode(dataTypeHolder* retType, varNameHolder* name, vector<ParameterNode> params, bool isVar, BlockExpressionNode* body);
    ~FunctionDefinitionNode();
    void print(ostream& out, const string& indent = "") override;
};

class ForwardDeclarationNode : public DeclarationNode {
private:
    TokenType declType; // KEYWORD_STRUCT, KEYWORD_UNION, or KEYWORD_ENUM
    string tagName;     // tag name of the forward declaration

public:
    ForwardDeclarationNode(TokenType type, string tag);
    ~ForwardDeclarationNode() {}
    void print(ostream& out, const string& indent = "") override;
};

class StructDefinitionNode : public DeclarationNode {
    friend class Parser;
private:
    bool isTagNamePresent;      // true if struct has a tag name
    string tagName;             // tag name (empty if anonymous)
    BlockExpressionNode* block; // struct body

public:
    StructDefinitionNode(bool hasTag, string tag, BlockExpressionNode* blk);
    ~StructDefinitionNode();
    void print(ostream& out, const string& indent = "") override;
};

class UnionDefinitionNode : public DeclarationNode {
    friend class Parser;
private:
    bool isTagNamePresent;      // true if union has a tag name
    string tagName;             // tag name (empty if anonymous)
    BlockExpressionNode* block; // union body

public:
    UnionDefinitionNode(bool hasTag, string tag, BlockExpressionNode* blk);
    ~UnionDefinitionNode();
    void print(ostream& out, const string& indent = "") override;
};

class EnumDefinitionNode : public DeclarationNode {
    friend class Parser;
private:
    bool isTagNamePresent;        // true if enum has a tag name
    string tagName;               // tag name (empty if anonymous)
    EnumBlockExpressionNode* block; // enum body

public:
    EnumDefinitionNode(bool hasTag, string tag, EnumBlockExpressionNode* blk);
    ~EnumDefinitionNode();
    void print(ostream& out, const string& indent = "") override;
};

class EnumDeclarationNode : public DeclarationNode {
public:
    EnumDeclarationNode() {}
    ~EnumDeclarationNode() {}
};

class TypedefDeclarationNode : public DeclarationNode {
private:
    vector<string> baseTokens;  // base type tokens (populates dataTypeHolder on use)
    varNameHolder nameProp;     // declarator shape (function pointer, array, etc.)

public:
    TypedefDeclarationNode(vector<string> tokens, varNameHolder* name);
    ~TypedefDeclarationNode() {}
    void print(ostream& out, const string& indent = "") override;
};

// ============================================================================
// SUPPORTING NODES
// ============================================================================

class ParameterNode : public ASTNode {
public:
    dataTypeHolder paramType;
    varNameHolder paramName;   

    ParameterNode(dataTypeHolder* type, varNameHolder* name);
    ParameterNode& operator=(const ParameterNode& other);

    static vector<ParameterNode> evaluateParams(Parser& parser);

    ~ParameterNode() {}
};

class ProgramNode : public ASTNode {
private:
    vector<DeclarationNode*> declarations; // All top-level declarations (functions, variables, structs, etc.)

public:
    ProgramNode(vector<DeclarationNode*> declarations) {
        this->declarations = declarations;
    }

    ProgramNode(vector<ASTNode*> astNodes) {
        for (ASTNode* node : astNodes) {
            DeclarationNode* declNode = dynamic_cast<DeclarationNode*>(node);
            if (declNode != nullptr) {
                declarations.push_back(declNode);
            }
        }
    }    
    
    ~ProgramNode() {
        // Clean up all declarations
        for (DeclarationNode* decl : declarations) {
            delete decl;
        }
    }
    
    vector<DeclarationNode*> getDeclarations() {
        return declarations;
    }
    
    void printAST(ostream& out);
};

class ArrayDeclaratorNode : public ASTNode {
public:
    ArrayDeclaratorNode() {}
    ~ArrayDeclaratorNode() {}
};

// Helper function to print statements - declared here
void printStatementsToFile(ostream& out, const vector<StatementNode*>& statements);

#endif
