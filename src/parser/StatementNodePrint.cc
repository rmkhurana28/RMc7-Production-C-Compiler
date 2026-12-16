#include "StatementNode.h"
#include "ExpressionNode.h"
#include "DeclarationNode.h"

using namespace std;

static void printASTNodeList(const vector<ASTNode*>& nodes, ostream& out, const string& indent, const char* emptyLabel = "(empty)") {
    if (nodes.empty()) {
        out << indent << emptyLabel << "\n";
        return;
    }

    for (ASTNode* node : nodes) {
        if (!node) {
            out << indent << "[NULL node]\n";
            continue;
        }
        if (StatementNode* stmt = dynamic_cast<StatementNode*>(node)) {
            stmt->print(out, indent);
        } else if (DeclarationNode* decl = dynamic_cast<DeclarationNode*>(node)) {
            decl->print(out, indent);
        } else if (BlockExpressionNode* nestedBlock = dynamic_cast<BlockExpressionNode*>(node)) {
            out << indent << "CompoundBlock:\n";
            printASTNodeList(nestedBlock->expressions, out, indent + "  ");
        } else if (ExpressionNode* expr = dynamic_cast<ExpressionNode*>(node)) {
            expr->print(out, indent);
            out << "\n";
        } else {
            out << indent << "[Unknown AST node]\n";
        }
    }
}

void ExpressionStatementNode::print(ostream& out, const string& indent) {
    printExprField(out, indent, "ExprStmt", expression, true);
}

void IfStatementNode::print(ostream& out, const string& indent) {
    out << indent << "IfStmt\n";
    printExprField(out, indent + "  ", "Cond", ifCond, true);
    out << indent << "  Then:\n";
    if (ifBlock) printASTNodeList(ifBlock->expressions, out, indent + "    ", "(empty block)");
    else out << indent << "    (null block)\n";

    if (elsePresent) {
        out << indent << "  Else:\n";
        if (elseBlock) printASTNodeList(elseBlock->expressions, out, indent + "    ", "(empty block)");
        else out << indent << "    (null block)\n";
    }
}

void WhileStatementNode::print(ostream& out, const string& indent) {
    out << indent << "WhileStmt\n";
    printExprField(out, indent + "  ", "Cond", whileCond, true);
    out << indent << "  Body:\n";
    if (whileBlock) printASTNodeList(whileBlock->expressions, out, indent + "    ");
    else out << indent << "    (empty)\n";
}

void DoWhileStatementNode::print(ostream& out, const string& indent) {
    out << indent << "DoWhileStmt\n";
    out << indent << "  Body:\n";
    if (doWhileBlock) printASTNodeList(doWhileBlock->expressions, out, indent + "    ");
    else out << indent << "    (empty)\n";
    printExprField(out, indent + "  ", "Cond", doWhileCond, true);
}

void ForStatementNode::print(ostream& out, const string& indent) {
    out << indent << "ForStmt\n";
    out << indent << "  Init:\n";
    printASTNodeList(forInits, out, indent + "    ");
    printExprField(out, indent + "  ", "Cond", forCond, true);
    printExprField(out, indent + "  ", "Incr", forIncr, true);
    out << indent << "  Body:\n";
    if (forBlock) printASTNodeList(forBlock->expressions, out, indent + "    ");
    else out << indent << "    (empty)\n";
}

void ReturnStatementNode::print(ostream& out, const string& indent) {
    if (retExpr) {
        printExprField(out, indent, "ReturnStmt", retExpr, true);
    } else {
        out << indent << "ReturnStmt (void)\n";
    }
}

void BreakStatementNode::print(ostream& out, const string& indent) {
    out << indent << "BreakStmt\n";
}

void ContinueStatementNode::print(ostream& out, const string& indent) {
    out << indent << "ContinueStmt\n";
}

void GotoStatementNode::print(ostream& out, const string& indent) {
    out << indent << "GotoStmt: ";
    if (gotoId) gotoId->print(out, "");
    else out << "NULL";
    out << "\n";
}

void LabelStatementNode::print(ostream& out, const string& indent) {
    out << indent << "LabelStmt: ";
    if (labelId) labelId->print(out, "");
    else out << "NULL";
    out << "\n";
}

void SwitchStatementNode::print(ostream& out, const string& indent) {
    out << indent << "SwitchStmt\n";
    printExprField(out, indent + "  ", "Cond", switchCond, true);
    out << indent << "  Body:\n";
    if (switchBlock) printASTNodeList(switchBlock->expressions, out, indent + "    ");
    else out << indent << "    (empty)\n";
}

void CaseLabelNode::print(ostream& out, const string& indent) {
    printExprField(out, indent, "CaseLabel", caseExpr, true);
}

void DefaultLabelNode::print(ostream& out, const string& indent) {
    out << indent << "DefaultLabel\n";
}
