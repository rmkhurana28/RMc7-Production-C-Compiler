#include "ExpressionNode.h"
#include "StatementNode.h"
#include "DeclarationNode.h"
#include "Helper.h"
#include "../lexer/Token.h"
#include <sstream>

using namespace std;

string operatorToString(TokenType op) {
    switch(op) {
        case OP_PLUS: return "+";
        case OP_MINUS: return "-";
        case OP_STAR: return "*";
        case OP_SLASH: return "/";
        case OP_PERCENT: return "%";

        case OP_ASSIGN: return "=";
        case OP_PLUS_EQ: return "+=";
        case OP_MINUS_EQ: return "-=";
        case OP_STAR_EQ: return "*=";
        case OP_SLASH_EQ: return "/=";
        case OP_PERCENT_EQ: return "%=";
        case OP_AND_EQ: return "&=";
        case OP_OR_EQ: return "|=";
        case OP_XOR_EQ: return "^=";
        case OP_LSHIFT_EQ: return "<<=";
        case OP_RSHIFT_EQ: return ">>=";

        case OP_EQ_EQ: return "==";
        case OP_NOT_EQ: return "!=";
        case OP_LESS: return "<";
        case OP_GREATER: return ">";
        case OP_LESS_EQ: return "<=";
        case OP_GREATER_EQ: return ">=";

        case OP_AND_AND: return "&&";
        case OP_OR_OR: return "||";
        case OP_NOT: return "!";

        case OP_AND: return "&";
        case OP_OR: return "|";
        case OP_XOR: return "^";
        case OP_TILDE: return "~";
        case OP_LSHIFT: return "<<";
        case OP_RSHIFT: return ">>";

        case OP_PLUS_PLUS: return "++";
        case OP_MINUS_MINUS: return "--";

        case COMMA: return ",";
        case OP_QUESTION: return "?";
        case OP_COLON: return ":";

        default: return "UNKNOWN_OP";
    }
}

static bool isInlineLeafExpr(const ExpressionNode* expr) {
    return dynamic_cast<const LiteralNode*>(expr) != nullptr ||
           dynamic_cast<const IdentifierNode*>(expr) != nullptr;
}

void printExprField(ostream& out, const string& indent, const string& label, const ExpressionNode* expr, bool trailingNewline) {
    out << indent << label << ": ";
    if (!expr) {
        out << "NULL";
    } else if (isInlineLeafExpr(expr)) {
        expr->print(out, "");
    } else {
        out << "\n";
        expr->print(out, indent + "  ");
    }
    if (trailingNewline) out << "\n";
}

string formatTypeHolder(const dataTypeHolder* typeHolder) {
    if (!typeHolder) return "NULL";

    string out;
    auto addWord = [&](const string& word, TokenType tok) {
        out += word;
        for (const auto& starData : typeHolder->starDataArray) {
            if (starData.typeBeforeStar == tok && starData.numOfStars > 0) {
                out.append(starData.numOfStars, '*');
            }
        }
        out += " ";
    };

    for (TokenType tq : typeHolder->typeQualifiersArray) {
        if (tq == KEYWORD_CONST) addWord("const", tq);
        else if (tq == KEYWORD_VOLATILE) addWord("volatile", tq);
        else if (tq == KEYWORD_RESTRICT) addWord("restrict", tq);
    }
    for (TokenType sm : typeHolder->signModifiersArray) {
        if (sm == KEYWORD_SIGNED) addWord("signed", sm);
        else if (sm == KEYWORD_UNSIGNED) addWord("unsigned", sm);
    }
    for (TokenType szm : typeHolder->sizeModifiersArray) {
        if (szm == KEYWORD_SHORT) addWord("short", szm);
        else if (szm == KEYWORD_LONG) addWord("long", szm);
    }
    if (!typeHolder->baseTypeArray.empty()) {
        TokenType bt = typeHolder->baseTypeArray[0];
        if (bt == KEYWORD_INT) addWord("int", bt);
        else if (bt == KEYWORD_CHAR) addWord("char", bt);
        else if (bt == KEYWORD_VOID) addWord("void", bt);
        else if (bt == KEYWORD_FLOAT) addWord("float", bt);
        else if (bt == KEYWORD_DOUBLE) addWord("double", bt);
    }
    if (!typeHolder->trKeywordArray.empty()) {
        TokenType trk = typeHolder->trKeywordArray[0];
        if (trk == KEYWORD_STRUCT) out += "struct ";
        else if (trk == KEYWORD_UNION) out += "union ";
        else if (trk == KEYWORD_ENUM) out += "enum ";
        if (!typeHolder->trBaseArray.empty()) {
            out += typeHolder->trBaseArray[0] + " ";
        }
    }
    if (!typeHolder->tdNew.empty()) {
        out += typeHolder->tdNew[0] + " ";
    }

    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

void IntLiteralNode::print(ostream& out, const string& indent) const {
    out << indent << "IntLiteral(" << numLiteralValue << ")";
}

void FloatLiteralNode::print(ostream& out, const string& indent) const {
    out << indent << "FloatLiteral(" << floatLiteralValue << ")";
}

void DoubleLiteralNode::print(ostream& out, const string& indent) const {
    out << indent << "DoubleLiteral(" << doubleLiteralValue << ")";
}

void CharLiteralNode::print(ostream& out, const string& indent) const {
    out << indent << "CharLiteral('" << charLiteralValue << "')";
}

void StringLiteralNode::print(ostream& out, const string& indent) const {
    out << indent << "StringLiteral(\"" << stringLiteralValue << "\")";
}

void BoolLiteralNode::print(ostream& out, const string& indent) const {
    out << indent << "BoolLiteral(" << (boolLiteralValue ? "true" : "false") << ")";
}

void IdentifierNode::print(ostream& out, const string& indent) const {
    out << indent << "Identifier(" << identifierName << ")";
}

void BinaryOpNode::print(ostream& out, const string& indent) const {
    out << indent << "BinaryOp(" << operatorToString(binOpType) << ")\n";
    printExprField(out, indent + "  ", "Left", left, true);
    printExprField(out, indent + "  ", "Right", right, false);
}

void UnaryOpNode::print(ostream& out, const string& indent) const {
    out << indent << "UnaryOp(" << operatorToString(unOpType) << ", "
        << (isPrefix ? "prefix" : "postfix") << ")\n";
    printExprField(out, indent + "  ", "Operand", operand, false);
}

void TernaryOpNode::print(ostream& out, const string& indent) const {
    out << indent << "TernaryOp(?:)\n";
    printExprField(out, indent + "  ", "Cond", condition, true);
    printExprField(out, indent + "  ", "True", trueExpr, true);
    printExprField(out, indent + "  ", "False", falseExpr, false);
}

void FunctionCallNode::print(ostream& out, const string& indent) const {
    out << indent << "FunctionCall\n";
    printExprField(out, indent + "  ", "Func", functionExpr, !arguments.empty());
    if (!arguments.empty()) {
        out << indent << "  Args (" << arguments.size() << "):";
        for (size_t i = 0; i < arguments.size(); i++) {
            out << "\n";
            printExprField(out, indent + "    ", "[" + to_string(i + 1) + "]", arguments[i], false);
        }
    }
}

void ArrayAccessNode::print(ostream& out, const string& indent) const {
    out << indent << "ArrayAccess\n";
    printExprField(out, indent + "  ", "Array", arrayExpr, true);
    printExprField(out, indent + "  ", "Index", indexExpr, false);
}

void MemberAccessNode::print(ostream& out, const string& indent) const {
    out << indent << "MemberAccess(." << memberName << ")\n";
    printExprField(out, indent + "  ", "Object", objectExpr, false);
}

void PointerMemberAccessNode::print(ostream& out, const string& indent) const {
    out << indent << "PointerMemberAccess(->" << memberName << ")\n";
    printExprField(out, indent + "  ", "Pointer", pointerExpr, false);
}

void CastNode::print(ostream& out, const string& indent) const {
    out << indent << "Cast(" << formatTypeHolder(typeHolder) << ")\n";
    printExprField(out, indent + "  ", "Expr", expression, false);
}

void SizeofNode::print(ostream& out, const string& indent) const {
    if (isType) {
        out << indent << "Sizeof(" << formatTypeHolder(typeHolder) << ")";
    } else {
        out << indent << "Sizeof(expr)\n";
        printExprField(out, indent + "  ", "Expr", expression, false);
    }
}

void BlockExpressionNode::print(ostream& out, const string& indent) const {
    out << indent << "BlockExpr {\n";
    for (size_t i = 0; i < expressions.size(); i++) {
        if (expressions[i]) {
            if (ExpressionNode* exprNode = dynamic_cast<ExpressionNode*>(expressions[i])) {
                exprNode->print(out, indent + "  ");
                out << "\n";
            } else if (StatementNode* stmtNode = dynamic_cast<StatementNode*>(expressions[i])) {
                stmtNode->print(out, indent + "  ");
            } else if (DeclarationNode* declNode = dynamic_cast<DeclarationNode*>(expressions[i])) {
                declNode->print(out, indent + "  ");
            }
        }
    }
    out << indent << "}";
}

void EnumBlockExpressionNode::print(ostream& out, const string& indent) const {
    out << indent << "EnumBlock {\n";
    for (size_t i = 0; i < components.size(); i++) {
        out << indent << "  " << components[i].name;
        if (components[i].value != nullptr) {
            out << " = ";
            components[i].value->print(out, "");
        }
        if (i + 1 < components.size()) out << ",";
        out << "\n";
    }
    out << indent << "}";
}
