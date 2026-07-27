#ifndef INTERPRETER_H
#define INTERPRETER_H

#include <string>
#include <unordered_map>
#include <vector>

#include "ast.h"
#include "value.h"

// Ağaç yürüten değerlendirici: AST'yi dolaşarak programı çalıştırır.
// Değişkenleri tek bir global tabloda tutar.
class Interpreter {
public:
    void run(const std::vector<StmtPtr>& program);

private:
    std::unordered_map<std::string, Value> variables;

    void execStatement(const StmtPtr& stmt);
    void execBlock(const std::vector<StmtPtr>& body);
    void assign(const ExprPtr& target, const Value& value);

    Value eval(const ExprPtr& expr);
    Value evalBinary(const std::string& op, const Value& a, const Value& b);
    Value evalCompare(const std::string& op, const Value& a, const Value& b);
    Value evalCall(const CallExpr* call);
};

#endif
