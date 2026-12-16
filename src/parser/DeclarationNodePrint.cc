#include "DeclarationNode.h"
#include "StatementNode.h"
#include "../lexer/Token.h"
#include <sstream>

using namespace std;

string tokenToReadable(TokenType type) {
    switch(type) {
        case KEYWORD_INT: return "int";
        case KEYWORD_CHAR: return "char";
        case KEYWORD_SHORT: return "short";
        case KEYWORD_LONG: return "long";
        case KEYWORD_FLOAT: return "float";
        case KEYWORD_DOUBLE: return "double";
        case KEYWORD_VOID: return "void";
        case KEYWORD_SIGNED: return "signed";
        case KEYWORD_UNSIGNED: return "unsigned";
        case KEYWORD_CONST: return "const";
        case KEYWORD_VOLATILE: return "volatile";
        case KEYWORD_RESTRICT: return "restrict";
        case KEYWORD_STATIC: return "static";
        case KEYWORD_EXTERN: return "extern";
        case KEYWORD_AUTO: return "auto";
        case KEYWORD_REGISTER: return "register";
        case KEYWORD_TYPEDEF: return "typedef";
        case KEYWORD_STRUCT: return "struct";
        case KEYWORD_UNION: return "union";
        case KEYWORD_ENUM: return "enum";
        default: return tokenTypeToString(type);
    }
}

string getDeclaratorName(const varNameHolder& holder) {
    for (const auto& prop : holder.namePropArray) {
        if (prop.type == VAR_NAME) return prop.varName;
    }
    return "";
}

string formatDeclaratorShape(const varNameHolder& holder) {
    if (holder.namePropArray.empty()) return "[empty]";
    string res = "[";
    for (size_t i = 0; i < holder.namePropArray.size(); i++) {
        if (i > 0) res += ", ";
        const auto& prop = holder.namePropArray[i];
        switch (prop.type) {
            case VAR_NAME:
                res += "VAR_NAME";
                break;
            case POINTOR:
                res += "POINTOR(" + to_string(prop.numPointor) + ")";
                break;
            case ARRAY:
                res += prop.arrayExpr ? "ARRAY(index)" : "ARRAY(N/A)";
                break;
            case FUNC:
                res += "FUNC(";
                if (!prop.funcParams.empty()) {
                    res += to_string(prop.funcParams.size());
                    if (prop.isVariadic) res += ", ...";
                } else if (prop.isVariadic) {
                    res += "...";
                } else {
                    res += "0";
                }
                res += ")";
                break;
        }
    }
    res += "]";
    return res;
}

string formatDeclType(const dataTypeHolder& typeHolder, bool qualifierStars, bool trailingStars) {
    string res;
    auto appendStars = [&](TokenType tok) {
        for (const auto& starData : typeHolder.starDataArray) {
            if (starData.typeBeforeStar == tok && starData.numOfStars > 0) {
                res.append(starData.numOfStars, '*');
            }
        }
    };

    for (auto sc : typeHolder.storageClassArray) res += tokenToReadable(sc) + " ";
    for (auto sm : typeHolder.signModifiersArray) res += tokenToReadable(sm) + " ";
    for (auto szm : typeHolder.sizeModifiersArray) res += tokenToReadable(szm) + " ";

    if (!typeHolder.baseTypeArray.empty()) {
        res += tokenToReadable(typeHolder.baseTypeArray[0]) + " ";
    } else if (!typeHolder.trKeywordArray.empty() && !typeHolder.trBaseArray.empty()) {
        res += tokenToReadable(typeHolder.trKeywordArray[0]) + " " + typeHolder.trBaseArray[0] + " ";
    } else if (!typeHolder.trBaseArray.empty()) {
        res += typeHolder.trBaseArray[0] + " ";
    } else if (!typeHolder.tdNew.empty()) {
        res += typeHolder.tdNew[0] + " ";
    }

    for (auto tq : typeHolder.typeQualifiersArray) {
        res += tokenToReadable(tq);
        if (qualifierStars) appendStars(tq);
        res += " ";
    }

    while (!res.empty() && res.back() == ' ') res.pop_back();

    if (trailingStars) {
        for (const auto& starData : typeHolder.starDataArray) {
            if (starData.numOfStars > 0) res.append(starData.numOfStars, '*');
        }
    }

    return res;
}

int findStarsInDataType(const dataTypeHolder& typeHolder) {
    if (!typeHolder.baseTypeArray.empty()) {
        TokenType baseType = typeHolder.baseTypeArray[0];
        for (const auto& starData : typeHolder.starDataArray) {
            if (starData.typeBeforeStar == baseType && starData.numOfStars > 0) {
                return starData.numOfStars;
            }
        }
    }
    for (const auto& starData : typeHolder.starDataArray) {
        TokenType t = starData.typeBeforeStar;
        if ((t == KEYWORD_SHORT || t == KEYWORD_LONG || t == KEYWORD_SIGNED || t == KEYWORD_UNSIGNED)
            && starData.numOfStars > 0) {
            return starData.numOfStars;
        }
    }
    return 0;
}

void printParametersRecursive(ostream& out, const vector<ParameterNode>& params, const string& indent) {
    for (size_t i = 0; i < params.size(); i++) {
        out << indent << "[" << (i + 1) << "] ";

        const auto& param = params[i];
        string paramName = getDeclaratorName(param.paramName);

        bool isAnonymous = param.paramName.namePropArray.empty() ||
                           (param.paramName.namePropArray.size() == 1 && param.paramName.namePropArray[0].type != VAR_NAME);

        if (!param.paramType.baseTypeArray.empty()) {
            for (const auto& qual : param.paramType.typeQualifiersArray) out << tokenToReadable(qual) << " ";
            for (const auto& sm : param.paramType.signModifiersArray) out << tokenToReadable(sm) << " ";
            for (const auto& szm : param.paramType.sizeModifiersArray) out << tokenToReadable(szm) << " ";
            out << tokenToReadable(param.paramType.baseTypeArray[0]);

            if (isAnonymous) {
                int stars = findStarsInDataType(param.paramType);
                if (stars > 0) out << " " << string(stars, '*');
            }
        } else if (!param.paramType.trBaseArray.empty()) {
            out << param.paramType.trBaseArray[0];
        } else if (!param.paramType.tdNew.empty()) {
            out << param.paramType.tdNew[0];
        }

        if (!paramName.empty()) out << " " << paramName;

        bool hasPointorInNameProp = false;
        for (const auto& nameProp : param.paramName.namePropArray) {
            if (nameProp.type == POINTOR) {
                hasPointorInNameProp = true;
                out << string(nameProp.numPointor, '*');
            } else if (nameProp.type == ARRAY) {
                out << "[]";
            } else if (nameProp.type == FUNC) {
                out << "()";
            }
        }

        int starsFromStarData = 0;
        if (!hasPointorInNameProp && !paramName.empty()) {
            starsFromStarData = findStarsInDataType(param.paramType);
            if (starsFromStarData > 0) out << string(starsFromStarData, '*');
        }

        if (!param.paramName.namePropArray.empty() || starsFromStarData > 0) {
            out << " [";
            bool first = true;
            for (const auto& nameProp : param.paramName.namePropArray) {
                if (!first) out << ", ";
                first = false;
                switch (nameProp.type) {
                    case VAR_NAME: out << "VAR_NAME"; break;
                    case POINTOR:  out << "POINTOR(" << nameProp.numPointor << ")"; break;
                    case ARRAY:    out << "ARRAY"; break;
                    case FUNC:     out << "FUNC(" << nameProp.funcParams.size() << ")"; break;
                }
            }
            if (starsFromStarData > 0) {
                if (!first) out << ", ";
                out << "POINTOR(" << starsFromStarData << ")";
            }
            out << "]";
        }
        out << "\n";

        int nestedFuncIndex = 0;
        for (const auto& nameProp : param.paramName.namePropArray) {
            if (nameProp.type == FUNC && !nameProp.funcParams.empty()) {
                nestedFuncIndex++;
                out << indent << "  Nested Params (" << nameProp.funcParams.size() << ") [FUNC #" << nestedFuncIndex << "]:\n";
                printParametersRecursive(out, nameProp.funcParams, indent + "    ");
            }
        }
    }
}

void VariableDeclarationNode::printParameters(ostream& out, const string& indent) {
    int funcIndex = 0;
    for (const auto& prop : varName.namePropArray) {
        if (prop.type == FUNC && !prop.funcParams.empty()) {
            funcIndex++;
            out << indent << "  Params (" << prop.funcParams.size() << ") [FUNC #" << funcIndex << "]:\n";
            printParametersRecursive(out, prop.funcParams, indent + "    ");
        }
    }
}

void VariableDeclarationNode::print(ostream& out, const string& indent) {
    string typeStr = formatDeclType(varDeclType, true, false);
    string nameStr = getDeclaratorName(varName);
    string shapeStr = formatDeclaratorShape(varName);

    out << indent << "VariableDecl: " << typeStr;
    if (!nameStr.empty()) out << " " << nameStr;
    out << " " << shapeStr << "\n";

    if (isArray) {
        out << indent << "  ArrayDims (" << arrDim << "):\n";
        int arrayCount = 0;
        for (const auto& prop : varName.namePropArray) {
            if (prop.type == ARRAY) {
                arrayCount++;
                ExpressionNode* exprNode = dynamic_cast<ExpressionNode*>(prop.arrayExpr);
                printExprField(out, indent + "    ", "[Dim " + to_string(arrayCount) + "]", exprNode, true);
            }
        }
    }

    if (isInit || initExpr) {
        printExprField(out, indent + "  ", "Init", initExpr, true);
    }

    printParameters(out, indent);
}

void FunctionDeclarationNode::print(ostream& out, const string& indent) {
    string retStr;
    if (!funcDeclType.baseTypeArray.empty()) {
        for (auto bt : funcDeclType.baseTypeArray) retStr += tokenToReadable(bt) + " ";
    } else if (!funcDeclType.trKeywordArray.empty() && !funcDeclType.trBaseArray.empty()) {
        retStr += tokenToReadable(funcDeclType.trKeywordArray[0]) + " " + funcDeclType.trBaseArray[0] + " ";
    } else if (!funcDeclType.tdNew.empty()) {
        retStr += funcDeclType.tdNew[0] + " ";
    }
    while (!retStr.empty() && retStr.back() == ' ') retStr.pop_back();

    string fnName = getDeclaratorName(funcName);
    string shapeStr = formatDeclaratorShape(funcName);

    out << indent << "FunctionDecl: " << retStr << " " << fnName << " " << shapeStr;
    if (isVariadic) out << " [variadic]";
    out << "\n";

    vector<ParameterNode> actualParams;
    bool foundParams = false;
    for (const auto& prop : funcName.namePropArray) {
        if (prop.type == FUNC) {
            actualParams = prop.funcParams;
            foundParams = true;
            break;
        }
    }
    if (!foundParams && !paramsArray.empty()) {
        actualParams = paramsArray;
        foundParams = true;
    }

    if (!foundParams || actualParams.empty()) {
        out << indent << "  Params: ()\n";
    } else {
        out << indent << "  Params (" << actualParams.size() << "):\n";
        printParametersRecursive(out, actualParams, indent + "    ");
    }

    int funcIndex = 0;
    for (const auto& prop : funcName.namePropArray) {
        if (prop.type == FUNC) {
            funcIndex++;
            if (funcIndex > 1 && !prop.funcParams.empty()) {
                out << indent << "  Return Type Modifiers (" << prop.funcParams.size() << " params):\n";
                printParametersRecursive(out, prop.funcParams, indent + "    ");
            }
        }
    }
}

void FunctionDefinitionNode::print(ostream& out, const string& indent) {
    string retStr = formatDeclType(funcDefType, false, true);
    string fnName = getDeclaratorName(funcName);
    string shapeStr = formatDeclaratorShape(funcName);

    out << indent << "FunctionDef: " << retStr << " " << fnName << " " << shapeStr;
    if (isVariadic) out << " [variadic]";
    out << "\n";

    int funcIndex = 0;
    for (const auto& prop : funcName.namePropArray) {
        if (prop.type == FUNC) {
            funcIndex++;
            out << indent << "  Params (" << prop.funcParams.size() << ") [FUNC #" << funcIndex << "]:";
            if (prop.funcParams.empty()) {
                out << " ()\n";
            } else {
                out << "\n";
                printParametersRecursive(out, prop.funcParams, indent + "    ");
            }
        }
    }

    size_t bodyCount = funcBody ? funcBody->expressions.size() : 0;
    out << indent << "  Body (" << bodyCount << " nodes):\n";
    if (funcBody && !funcBody->expressions.empty()) {
        for (size_t i = 0; i < funcBody->expressions.size(); i++) {
            ASTNode* node = funcBody->expressions[i];
            if (!node) {
                out << indent << "    [NULL node]\n";
            } else if (StatementNode* stmt = dynamic_cast<StatementNode*>(node)) {
                stmt->print(out, indent + "    ");
            } else if (DeclarationNode* decl = dynamic_cast<DeclarationNode*>(node)) {
                decl->print(out, indent + "    ");
            } else if (ExpressionNode* expr = dynamic_cast<ExpressionNode*>(node)) {
                expr->print(out, indent + "    ");
                out << "\n";
            } else {
                out << indent << "    [Unknown node type]\n";
            }
        }
    } else {
        out << indent << "    (empty body)\n";
    }
}

void ForwardDeclarationNode::print(ostream& out, const string& indent) {
    out << indent << "ForwardDecl: " << tokenToReadable(declType) << " " << tagName << "\n";
}

void StructDefinitionNode::print(ostream& out, const string& indent) {
    string name = tagName.empty() ? "(anonymous)" : tagName;
    size_t count = block ? block->expressions.size() : 0;
    out << indent << "StructDef: struct " << name << " (" << count << " members)\n";

    if (block && !block->expressions.empty()) {
        for (size_t i = 0; i < block->expressions.size(); i++) {
            if (DeclarationNode* memberDecl = dynamic_cast<DeclarationNode*>(block->expressions[i])) {
                memberDecl->print(out, indent + "  ");
            } else {
                out << indent << "  [Non-declaration member]\n";
            }
        }
    }
}

void UnionDefinitionNode::print(ostream& out, const string& indent) {
    string name = tagName.empty() ? "(anonymous)" : tagName;
    size_t count = block ? block->expressions.size() : 0;
    out << indent << "UnionDef: union " << name << " (" << count << " members)\n";

    if (block && !block->expressions.empty()) {
        for (size_t i = 0; i < block->expressions.size(); i++) {
            if (DeclarationNode* memberDecl = dynamic_cast<DeclarationNode*>(block->expressions[i])) {
                memberDecl->print(out, indent + "  ");
            } else {
                out << indent << "  [Non-declaration member]\n";
            }
        }
    }
}

void EnumDefinitionNode::print(ostream& out, const string& indent) {
    string name = tagName.empty() ? "(anonymous)" : tagName;
    size_t count = block ? block->components.size() : 0;
    out << indent << "EnumDef: enum " << name << " (" << count << " enumerators)\n";

    if (block && !block->components.empty()) {
        for (size_t i = 0; i < block->components.size(); i++) {
            out << indent << "  [" << (i + 1) << "] " << block->components[i].name;
            if (block->components[i].value != nullptr) {
                out << " = ";
                block->components[i].value->print(out, "");
            } else {
                out << " (auto)";
            }
            out << "\n";
        }
    }
}

void TypedefDeclarationNode::print(ostream& out, const string& indent) {
    string baseStr;
    for (size_t i = 0; i < baseTokens.size(); i++) {
        if (i > 0) baseStr += " ";
        baseStr += baseTokens[i];
    }
    string alias = getDeclaratorName(nameProp);
    if (alias.empty()) alias = "(not set)";

    out << indent << "TypedefDecl: typedef " << baseStr << " " << alias
        << " " << formatDeclaratorShape(nameProp) << "\n";
}

void ProgramNode::printAST(ostream& out) {
    out << "========================================\n";
    out << "  PHASE 2.1 - DECLARATIONS AST\n";
    out << "========================================\n";
    out << "Total Declarations: " << declarations.size() << "\n\n";

    for (size_t i = 0; i < declarations.size(); i++) {
        out << "[" << (i + 1) << "] ";
        declarations[i]->print(out, "");
        out << "\n";
    }
}

void printStatementsToFile(ostream& out, const vector<StatementNode*>& statements) {
    if (statements.empty()) return;

    out << "========================================\n";
    out << "  EXPRESSION STATEMENTS\n";
    out << "========================================\n";
    out << "Total Statements: " << statements.size() << "\n\n";

    for (size_t i = 0; i < statements.size(); i++) {
        out << "[" << (i + 1) << "] ";
        if (statements[i]) statements[i]->print(out, "");
        else out << "NULL statement\n";
        out << "\n";
    }
}
